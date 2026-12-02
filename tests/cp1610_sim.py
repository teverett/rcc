#!/usr/bin/env python3
"""CP1610 instruction-set simulator for rcc's cp1610 and cp1610-intv targets.

Instruction semantics follow MAME's src/devices/cpu/cp1610/cp1610.cpp: the flag rules
(S/Z/C/OV), the 10-bit opcode decode, JSR/J's two-word address encoding, R4/R5 post-increment
addressing, and R6 as an upward-growing stack (a store through R6 writes then increments, a load
through R6 decrements then reads). SDBD, interrupts and the external branch conditions are not
modelled; executing one of them stops the run with an error.

--machine=flat (plain cp1610): 64K words of RAM, image loaded at --base (default $1000).

--machine=intv: the Intellivision memory map from MAME's src/mame/mattel/intv.cpp - STIC
registers $0000-$003F (with MAME's read-back masks and the $0021 mode-select side effect),
8-bit Scratchpad RAM $0100-$01EF, the AY-3-8914 PSG $01F0-$01FF (8-bit registers; R14/R15 read
back the hand-controller values given with --controller), 16-bit System RAM $0200-$035F, 8-bit
GRAM $3800-$39FF, and the cartridge image as ROM from --base (default $5000). A write anywhere
else (ROM included) stops the run with an error, so a program that relies on RAM the console
doesn't have fails here instead of passing.

The image file holds one CP1610 word per two bytes, low byte first. The run ends at HLT and
prints r0 (signed) followed by every --dump range and, with --machine=intv, the STIC mode.
"""

import argparse
import sys

S = 0x80
Z = 0x40
OV = 0x20
C = 0x10


class SimError(Exception):
    pass


class FlatMemory:
    def __init__(self):
        self.words = [0] * 0x10000

    def load(self, base, words):
        for i, w in enumerate(words):
            self.words[(base + i) & 0xFFFF] = w

    def read(self, addr):
        return self.words[addr & 0xFFFF]

    def write(self, addr, value):
        self.words[addr & 0xFFFF] = value & 0xFFFF


class IntvMemory:
    STIC_REGS = 0x33

    def __init__(self, controllers):
        self.words = [0xFFFF] * 0x10000
        self.rom = set()
        self.stic = [0] * 0x40
        self.color_stack_mode = None
        self.display_enabled = False
        self.psg = [0] * 16
        self.controllers = controllers
        for a in range(0x0100, 0x01F0):
            self.words[a] = 0
        for a in range(0x0200, 0x0360):
            self.words[a] = 0
        for a in range(0x3800, 0x3A00):
            self.words[a] = 0

    def load(self, base, words):
        for i, w in enumerate(words):
            a = (base + i) & 0xFFFF
            self.words[a] = w
            self.rom.add(a)

    def read(self, addr):
        addr &= 0xFFFF
        if addr < 0x40:
            return self.stic_read(addr)
        if 0x01F0 <= addr <= 0x01FF:
            r = addr - 0x01F0
            if r == 14:
                return self.controllers[0] & 0xFF
            if r == 15:
                return self.controllers[1] & 0xFF
            return self.psg[r] & 0xFF
        return self.words[addr]

    def stic_read(self, r):
        v = self.stic[r]
        if r < 0x08:
            return 0x3800 | (v & 0x07FF)
        if r < 0x10:
            return 0x3000 | (v & 0x0FFF)
        if r < 0x18:
            return v & 0x3FFF
        if r < 0x20:
            return 0x3C00 | (v & 0x03FF)
        if r == 0x21:
            self.color_stack_mode = True
            return 0x3FFF
        if r == 0x20:
            return 0x3FFF
        if 0x28 <= r <= 0x2C:
            return 0x3FF0 | (v & 0x000F)
        if r in (0x30, 0x31):
            return 0x3FF8 | (v & 0x0007)
        if r == 0x32:
            return 0x3FFC | (v & 0x0003)
        return 0x3FFF

    def write(self, addr, value):
        addr &= 0xFFFF
        value &= 0xFFFF
        if addr < 0x40:
            if addr >= self.STIC_REGS:
                raise SimError("write to unmapped STIC address $%04X" % addr)
            if addr == 0x20:
                self.display_enabled = True
            elif addr == 0x21:
                self.color_stack_mode = False
            elif 0x18 <= addr < 0x20:
                value &= ~(1 << (addr - 0x18)) & 0xFFFF
            self.stic[addr] = value
            return
        if 0x0100 <= addr <= 0x01EF:
            self.words[addr] = value & 0xFF
            return
        if 0x01F0 <= addr <= 0x01FF:
            self.psg[addr - 0x01F0] = value & 0xFF
            return
        if 0x0200 <= addr <= 0x035F:
            self.words[addr] = value
            return
        if 0x3800 <= addr <= 0x39FF:
            self.words[addr] = value & 0xFF
            return
        if addr in self.rom:
            raise SimError("write to cartridge ROM at $%04X" % addr)
        raise SimError("write to unmapped address $%04X" % addr)


class CP1610:
    def __init__(self, mem, pc):
        self.mem = mem
        self.r = [0] * 8
        self.r[7] = pc & 0xFFFF
        self.flags = 0
        self.halted = False

    def fetch(self):
        w = self.mem.read(self.r[7])
        self.r[7] = (self.r[7] + 1) & 0xFFFF
        return w

    def set_sz(self, n):
        n &= 0xFFFF
        if n == 0:
            self.flags |= Z
        elif n & 0x8000:
            self.flags |= S

    def set_sz_shift_right(self, n):
        self.set_sz(n)
        self.flags &= ~S
        if n & 0x80:
            self.flags |= S

    def set_cov(self, n, m, sub):
        pp = n + m
        if pp & 0x10000:
            self.flags |= C
        if (n ^ pp) & (~(m ^ n)) & 0x8000:
            self.flags |= OV
        if sub and m == 0x8000:
            self.flags ^= OV

    def add_op(self, d, data):
        self.flags &= ~(S | Z | C | OV)
        self.set_cov(self.r[d], data, False)
        self.r[d] = (self.r[d] + data) & 0xFFFF
        self.set_sz(self.r[d])

    def sub_value(self, a, b, store_d=None):
        neg = ((b ^ 0xFFFF) + 1)
        self.flags &= ~(S | Z | C | OV)
        self.set_cov(a, neg, True)
        res = (a + neg) & 0xFFFF
        self.set_sz(res)
        if store_d is not None:
            self.r[store_d] = res

    def read_indirect(self, m):
        if m == 6:
            self.r[6] = (self.r[6] - 1) & 0xFFFF
            return self.mem.read(self.r[6])
        v = self.mem.read(self.r[m])
        if m in (4, 5, 7):
            self.r[m] = (self.r[m] + 1) & 0xFFFF
        return v

    def operand(self, mode):
        if mode == 0:
            return self.mem.read(self.fetch())
        return self.read_indirect(mode)

    def branch(self, op):
        offset = self.fetch()
        if op & 0x10:
            raise SimError("external-condition branch $%03X not modelled" % op)
        cond = op & 0x7
        negate = bool(op & 0x8)
        f = self.flags
        sv = bool(f & S) != bool(f & OV)
        taken = [
            True,
            bool(f & C),
            bool(f & OV),
            not (f & S),
            bool(f & Z),
            sv,
            bool(f & Z) or sv,
            bool(f & C) != bool(f & S),
        ][cond]
        if negate:
            taken = not taken
        if taken:
            if op & 0x20:
                offset ^= 0xFFFF
            self.r[7] = (self.r[7] + offset) & 0xFFFF

    def shift(self, op):
        kind = (op >> 3) & 7
        two = bool(op & 4)
        reg = op & 3
        v = self.r[reg]
        f = self.flags
        if kind == 0:
            if two:
                raise SimError("DSWAP not modelled")
            v = ((v << 8) | (v >> 8)) & 0xFFFF
            self.flags &= ~(S | Z)
            self.set_sz(v)
            self.flags &= ~S
            if v & 0x80:
                self.flags |= S
        elif kind == 1:
            v = (v << (2 if two else 1)) & 0xFFFF
            self.flags &= ~(S | Z)
            self.set_sz(v)
        elif kind == 2:
            if two:
                offset = (2 if f & C else 0) | (1 if f & OV else 0)
                self.flags &= ~(S | Z | C | OV)
                if v & 0x8000:
                    self.flags |= C
                if v & 0x4000:
                    self.flags |= OV
                v = ((v << 2) + offset) & 0xFFFF
            else:
                offset = 1 if f & C else 0
                self.flags &= ~(S | Z | C)
                if v & 0x8000:
                    self.flags |= C
                v = ((v << 1) + offset) & 0xFFFF
            self.set_sz(v)
        elif kind == 3:
            if two:
                self.flags &= ~(S | Z | C | OV)
                if v & 0x8000:
                    self.flags |= C
                if v & 0x4000:
                    self.flags |= OV
                v = (v << 2) & 0xFFFF
            else:
                self.flags &= ~(S | Z | C)
                if v & 0x8000:
                    self.flags |= C
                v = (v << 1) & 0xFFFF
            self.set_sz(v)
        elif kind == 4:
            v = v >> (2 if two else 1)
            self.flags &= ~(S | Z)
            self.set_sz_shift_right(v)
        elif kind == 5:
            sv = v - 0x10000 if v & 0x8000 else v
            v = (sv >> (2 if two else 1)) & 0xFFFF
            self.flags &= ~(S | Z)
            self.set_sz_shift_right(v)
        elif kind == 6:
            if two:
                offset = (0x4000 if f & C else 0) | (0x8000 if f & OV else 0)
                self.flags &= ~(S | Z | C | OV)
                if v & 1:
                    self.flags |= C
                if v & 2:
                    self.flags |= OV
                v = ((v >> 2) + offset) & 0xFFFF
            else:
                offset = 0x8000 if f & C else 0
                self.flags &= ~(S | Z | C)
                if v & 1:
                    self.flags |= C
                v = ((v >> 1) + offset) & 0xFFFF
            self.set_sz_shift_right(v)
        else:
            sv = v - 0x10000 if v & 0x8000 else v
            if two:
                self.flags &= ~(S | Z | C | OV)
                if v & 1:
                    self.flags |= C
                if v & 2:
                    self.flags |= OV
                v = (sv >> 2) & 0xFFFF
            else:
                self.flags &= ~(S | Z | C)
                if v & 1:
                    self.flags |= C
                v = (sv >> 1) & 0xFFFF
            self.set_sz_shift_right(v)
        self.r[reg] = v

    def step(self):
        op = self.fetch() & 0x3FF
        if op < 0x008:
            if op == 0x000:
                self.halted = True
            elif op == 0x004:
                a1 = self.fetch()
                a2 = self.fetch()
                kind = a1 & 0x303
                addr = ((a1 & 0x0FC) << 8) | (a2 & 0x3FF)
                if kind & 3 == 3:
                    raise SimError("illegal jump encoding")
                reg = (kind >> 8) & 3
                if reg != 3:
                    self.r[4 + reg] = self.r[7]
                self.r[7] = addr
            elif op == 0x006:
                self.flags &= ~C
            elif op == 0x007:
                self.flags |= C
            elif op in (0x002, 0x003, 0x005):
                pass
            else:
                raise SimError("SDBD not modelled")
            return
        if op < 0x040:
            grp = op >> 3
            n = op & 7
            v = self.r[n]
            if grp == 1:
                self.r[n] = (v + 1) & 0xFFFF
                self.flags &= ~(S | Z)
                self.set_sz(self.r[n])
            elif grp == 2:
                self.r[n] = (v - 1) & 0xFFFF
                self.flags &= ~(S | Z)
                self.set_sz(self.r[n])
            elif grp == 3:
                self.r[n] = v ^ 0xFFFF
                self.flags &= ~(S | Z)
                self.set_sz(self.r[n])
            elif grp == 4:
                temp = ((v ^ 0xFFFF) + 1)
                self.flags &= ~(S | Z | C | OV)
                self.set_cov(0, temp, True)
                self.r[n] = temp & 0xFFFF
                self.set_sz(self.r[n])
            elif grp == 5:
                offset = 1 if self.flags & C else 0
                self.flags &= ~(S | Z | C | OV)
                self.set_cov(v, offset, False)
                self.r[n] = (v + offset) & 0xFFFF
                self.set_sz(self.r[n])
            elif grp == 6:
                if n < 4:
                    self.r[n] = ((self.flags << 8) | self.flags) & 0xFFFF
                elif n == 4 or n == 5:
                    pass
                else:
                    raise SimError("SIN not modelled")
            else:
                self.flags = v & 0xF0
            return
        if op < 0x080:
            self.shift(op)
            return
        if op < 0x200:
            grp = op >> 6
            s = (op >> 3) & 7
            d = op & 7
            if grp == 2:
                self.r[d] = self.r[s]
                self.flags &= ~(S | Z)
                self.set_sz(self.r[d])
            elif grp == 3:
                self.flags &= ~(S | Z | C | OV)
                self.set_cov(self.r[s], self.r[d], False)
                self.r[d] = (self.r[d] + self.r[s]) & 0xFFFF
                self.set_sz(self.r[d])
            elif grp == 4:
                self.sub_value(self.r[d], self.r[s], d)
            elif grp == 5:
                self.sub_value(self.r[d], self.r[s])
            elif grp == 6:
                self.r[d] &= self.r[s]
                self.flags &= ~(S | Z)
                self.set_sz(self.r[d])
            else:
                self.r[d] ^= self.r[s]
                self.flags &= ~(S | Z)
                self.set_sz(self.r[d])
            return
        if op < 0x240:
            self.branch(op)
            return
        grp = op >> 6
        mode = (op >> 3) & 7
        reg = op & 7
        if grp == 9:
            if mode == 0:
                self.mem.write(self.fetch(), self.r[reg])
            else:
                self.mem.write(self.r[mode], self.r[reg])
                if mode >= 4:
                    self.r[mode] = (self.r[mode] + 1) & 0xFFFF
            return
        data = self.operand(mode)
        if grp == 10:
            self.r[reg] = data
        elif grp == 11:
            self.add_op(reg, data)
        elif grp == 12:
            self.sub_value(self.r[reg], data, reg)
        elif grp == 13:
            self.sub_value(self.r[reg], data)
        elif grp == 14:
            self.r[reg] &= data
            self.flags &= ~(S | Z)
            self.set_sz(self.r[reg])
        else:
            self.r[reg] ^= data
            self.flags &= ~(S | Z)
            self.set_sz(self.r[reg])


def parse_int(text):
    return int(text, 0)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image")
    ap.add_argument("--machine", choices=["flat", "intv"], default="flat")
    ap.add_argument("--base", type=parse_int)
    ap.add_argument("--steps", type=int, default=5_000_000)
    ap.add_argument("--dump", action="append", default=[], help="ADDR:COUNT word range to print")
    ap.add_argument("--controller", default="0xFF,0xFF",
                    help="values read back from PSG R14 ($01FE) and R15 ($01FF)")
    args = ap.parse_args()

    with open(args.image, "rb") as f:
        data = f.read()
    if len(data) % 2:
        print("ERROR odd-sized image")
        return 1
    words = [data[i] | (data[i + 1] << 8) for i in range(0, len(data), 2)]

    if args.machine == "intv":
        ctl = [parse_int(x) for x in args.controller.split(",")]
        mem = IntvMemory(ctl)
        base = 0x5000 if args.base is None else args.base
    else:
        mem = FlatMemory()
        base = 0x1000 if args.base is None else args.base
    mem.load(base, words)
    cpu = CP1610(mem, base)

    try:
        for _ in range(args.steps):
            cpu.step()
            if cpu.halted:
                break
        else:
            print("TIMEOUT")
            return 0
    except SimError as e:
        print("ERROR %s (pc=$%04X)" % (e, (cpu.r[7] - 1) & 0xFFFF))
        return 0

    r0 = cpu.r[0]
    print(r0 - 0x10000 if r0 & 0x8000 else r0)
    for spec in args.dump:
        addr_text, count_text = spec.split(":")
        addr = parse_int(addr_text)
        count = parse_int(count_text)
        vals = [mem.read(addr + i) if not (args.machine == "intv" and addr + i < 0x40)
                else mem.stic[addr + i] for i in range(count)]
        print("%04X: %s" % (addr, " ".join("%04X" % v for v in vals)))
    if args.machine == "intv":
        mode = {None: "unset", True: "color-stack", False: "fgbg"}[mem.color_stack_mode]
        print("mode: %s display: %s" % (mode, "on" if mem.display_enabled else "off"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
