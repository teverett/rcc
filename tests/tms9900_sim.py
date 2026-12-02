#!/usr/bin/env python3
"""TMS9900 instruction-set simulator for rcc's tms9900 target and the TI-99/4A runtime.

Instruction semantics follow MAME's src/devices/cpu/tms9900/tms9900.cpp: status bits L>, A>,
EQ, C, OV and OP; `C S,D`/`CI R,imm` compare the first operand to the second (L> means first >
second, unsigned); byte operands are the high byte of a register or the addressed memory byte;
`*Rn+` steps by 1 for byte operations and 2 for word operations; a shift count of 0 takes the
count from R0's low nibble, and 0 there means 16; LDCR/STCR move bits least significant first
and use a byte operand for counts 1-8; CRU bit addresses are (R12 >> 1) plus the signed
displacement or bit index. Interrupts, XOP and the external instructions (IDLE, RSET, CKON,
CKOF, LREX) are not modelled; executing one stops the run with an error.

machine="flat": 64K of RAM; the CRU reads 1 and ignores writes.

machine="ti994a": the TI-99/4A memory map from MAME's src/mame/ti/ti99_4x.cpp, with the 32K
memory expansion - console ROM $0000-$1FFF, low expansion RAM $2000-$3FFF, scratchpad RAM
$8300-$83FF (mirrored over $8000-$83FF), the sound chip's write port $8400, the TMS9918A VDP
(read data $8800, read status $8802, write data $8C00, write address/register $8C02), and high
expansion RAM $A000-$FFFF. A write anywhere else stops the run with an error, as does a
program image that doesn't fit the low expansion. The CRU holds the console's TMS9901: bit 0
selects clock mode, bits 1-14 load (clock mode) the 14-bit decrementer, which counts down once
every `timer_divisor` instructions and is latched into the read register while clock mode is
off; P2-P4 (bits 18-20) select keyboard column 0-7 (6 and 7 are joysticks 1 and 2), INT3-INT10
(bits 3-10) read that column's rows active-low, P5 (bit 21) written 0 makes INT7 read the Alpha
Lock key, P6-P9 (bits 22-25) are the cassette motors, audio gate and tape output, and bit 27
reads the tape input.

The image file is loaded at `base` (default $2000); the run starts there and ends at the first
`JMP $` (the halt loop rcc's _start ends with).
"""

import argparse
import sys

ST_LGT = 0x8000
ST_AGT = 0x4000
ST_EQ = 0x2000
ST_C = 0x1000
ST_OV = 0x0800
ST_OP = 0x0400


class SimError(Exception):
    pass


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s8(v):
    v &= 0xFF
    return v - 0x100 if v & 0x80 else v


class VDP:
    def __init__(self):
        self.vram = bytearray(16384)
        self.regs = [0] * 8
        self.addr = 0
        self.latch = None
        self.status = 0
        self.reg_writes = []

    def write_data(self, value):
        self.latch = None
        self.vram[self.addr] = value & 0xFF
        self.addr = (self.addr + 1) & 0x3FFF

    def read_data(self):
        self.latch = None
        value = self.vram[self.addr]
        self.addr = (self.addr + 1) & 0x3FFF
        return value

    def write_ctrl(self, value):
        value &= 0xFF
        if self.latch is None:
            self.latch = value
            return
        first = self.latch
        self.latch = None
        if value & 0x80:
            self.regs[value & 7] = first
            self.reg_writes.append((value & 7, first))
        else:
            self.addr = ((value & 0x3F) << 8) | first

    def read_status(self):
        self.latch = None
        value = self.status
        self.status &= 0x1F
        return value


class TMS9901:
    def __init__(self):
        self.clock_mode = False
        self.clock_register = 0
        self.decrementer = 0
        self.read_register = 0
        self.outputs = {}
        self.keys = set()
        self.joysticks = [0, 0]
        self.alpha_lock = False
        self.tape_in = 0
        self.tape_out_writes = []

    def column(self):
        return (self.outputs.get(2, 0) | self.outputs.get(3, 0) << 1 | self.outputs.get(4, 0) << 2)

    def row_bits(self):
        col = self.column()
        if col >= 6:
            bits = 0xFF
            joy = self.joysticks[col - 6]
            for n in range(5):
                if joy & (1 << n):
                    bits &= ~(1 << n)
            return bits
        bits = 0xFF
        for (kc, kr) in self.keys:
            if kc == col:
                bits &= ~(1 << kr)
        return bits

    def tick(self):
        if self.decrementer == 0:
            if self.clock_register:
                self.decrementer = self.clock_register
        else:
            self.decrementer = (self.decrementer - 1) & 0x3FFF
        if not self.clock_mode:
            self.read_register = self.decrementer

    def read(self, bit):
        if bit == 0:
            return 1 if self.clock_mode else 0
        if bit < 16:
            if self.clock_mode:
                if bit == 15:
                    return 1
                return (self.read_register >> (bit - 1)) & 1
            if 3 <= bit <= 10:
                if bit == 7 and self.outputs.get(5, 1) == 0 and self.column() < 6:
                    return 0 if self.alpha_lock else 1
                return (self.row_bits() >> (bit - 3)) & 1
            return 1
        p = bit - 16
        if p in self.outputs:
            return self.outputs[p]
        if p == 11:
            return self.tape_in
        return 1

    def write(self, bit, value):
        value = 1 if value else 0
        if bit == 0:
            self.clock_mode = bool(value)
            return
        if bit < 16:
            if self.clock_mode and bit < 15:
                if value:
                    self.clock_register |= 1 << (bit - 1)
                else:
                    self.clock_register &= ~(1 << (bit - 1))
                self.decrementer = self.clock_register
            return
        p = bit - 16
        self.outputs[p] = value
        if p == 9:
            self.tape_out_writes.append(value)


class TMS9900Sim:
    def __init__(self, image, machine="ti994a", base=0x2000, max_steps=20000000,
                 vblank_every=0, timer_divisor=4):
        self.machine = machine
        self.mem = bytearray(0x10000)
        self.vdp = VDP()
        self.psi = TMS9901()
        self.sound = []
        self.cru_writes = []
        self.max_steps = max_steps
        self.vblank_every = vblank_every
        self.timer_divisor = timer_divisor
        if machine == "ti994a" and base + len(image) > 0x4000:
            raise SimError("image ends at $%04X, past the low memory expansion ($3FFF)"
                           % (base + len(image) - 1))
        self.mem[base:base + len(image)] = image
        self.pc = base
        self.wp = 0
        self.st = 0
        self.steps = 0

    # --- memory ------------------------------------------------------------------------

    def _check_write(self, addr):
        if self.machine != "ti994a":
            return
        if 0x2000 <= addr < 0x4000 or addr >= 0xA000 or 0x8000 <= addr < 0x8400:
            return
        raise SimError("write to $%04X at PC $%04X, outside RAM" % (addr, self.pc))

    def _ram_addr(self, addr):
        if self.machine == "ti994a" and 0x8000 <= addr < 0x8400:
            return 0x8300 | (addr & 0xFF)
        return addr

    def read_byte(self, addr):
        addr &= 0xFFFF
        if self.machine == "ti994a" and 0x8400 <= addr < 0xA000:
            if 0x8800 <= addr < 0x8C00:
                if addr & 1:
                    return 0
                if addr & 2:
                    return self.vdp.read_status()
                return self.vdp.read_data()
            return 0
        return self.mem[self._ram_addr(addr)]

    def write_byte(self, addr, value):
        addr &= 0xFFFF
        value &= 0xFF
        if self.machine == "ti994a" and 0x8400 <= addr < 0xA000:
            if addr & 1:
                raise SimError("odd-address byte write to $%04X at PC $%04X (only the high "
                               "byte reaches the 8-bit peripherals)" % (addr, self.pc))
            if 0x8400 <= addr < 0x8800:
                self.sound.append(value)
                return
            if 0x8C00 <= addr < 0x9000:
                if addr & 2:
                    self.vdp.write_ctrl(value)
                else:
                    self.vdp.write_data(value)
                return
            raise SimError("write to $%04X at PC $%04X, outside RAM" % (addr, self.pc))
        self._check_write(addr)
        self.mem[self._ram_addr(addr)] = value

    def read_word(self, addr):
        addr &= 0xFFFE
        if self.machine == "ti994a" and 0x8400 <= addr < 0xA000:
            return self.read_byte(addr) << 8
        a = self._ram_addr(addr)
        return self.mem[a] << 8 | self.mem[a + 1]

    def write_word(self, addr, value):
        addr &= 0xFFFE
        if self.machine == "ti994a" and 0x8400 <= addr < 0xA000:
            self.write_byte(addr, value >> 8)
            return
        self._check_write(addr)
        a = self._ram_addr(addr)
        self.mem[a] = (value >> 8) & 0xFF
        self.mem[a + 1] = value & 0xFF

    def reg(self, n):
        return self.read_word(self.wp + 2 * n)

    def set_reg(self, n, value):
        self.write_word(self.wp + 2 * n, value & 0xFFFF)

    def fetch(self):
        w = self.read_word(self.pc)
        self.pc = (self.pc + 2) & 0xFFFF
        return w

    # --- CRU ---------------------------------------------------------------------------

    def cru_read(self, bit):
        bit &= 0xFFF
        if self.machine == "ti994a" and bit < 0x400:
            return self.psi.read(bit & 31)
        return 1

    def cru_write(self, bit, value):
        bit &= 0xFFF
        self.cru_writes.append((bit, 1 if value else 0))
        if self.machine == "ti994a" and bit < 0x400:
            self.psi.write(bit & 31, value)

    # --- status ------------------------------------------------------------------------

    def set_bit(self, mask, cond):
        if cond:
            self.st |= mask
        else:
            self.st &= ~mask

    def compare(self, v1, v2, byte=False):
        if byte:
            self.set_bit(ST_EQ, v1 == v2)
            self.set_bit(ST_LGT, (v1 & 0xFF) > (v2 & 0xFF))
            self.set_bit(ST_AGT, s8(v1) > s8(v2))
        else:
            self.set_bit(ST_EQ, (v1 & 0xFFFF) == (v2 & 0xFFFF))
            self.set_bit(ST_LGT, (v1 & 0xFFFF) > (v2 & 0xFFFF))
            self.set_bit(ST_AGT, s16(v1) > s16(v2))

    def lae(self, v, byte=False):
        self.compare(v, 0, byte)
        if byte:
            self.set_bit(ST_OP, bin(v & 0xFF).count("1") & 1)

    # --- operands ----------------------------------------------------------------------

    def operand_addr(self, t, r, byte):
        if t == 0:
            return self.wp + 2 * r
        if t == 1:
            return self.reg(r)
        if t == 2:
            disp = self.fetch()
            return (disp + (self.reg(r) if r else 0)) & 0xFFFF
        a = self.reg(r)
        self.set_reg(r, a + (1 if byte else 2))
        return a

    def read_op(self, addr, byte):
        return self.read_byte(addr) if byte else self.read_word(addr)

    def write_op(self, addr, value, byte):
        if byte:
            self.write_byte(addr, value)
        else:
            self.write_word(addr, value)

    # --- execution ---------------------------------------------------------------------

    def run(self):
        while True:
            if self.steps >= self.max_steps:
                raise SimError("no halt after %d instructions (PC $%04X)" % (self.steps, self.pc))
            self.steps += 1
            if self.machine == "ti994a":
                if self.timer_divisor and self.steps % self.timer_divisor == 0:
                    self.psi.tick()
                if self.vblank_every and self.steps % self.vblank_every == 0:
                    self.vdp.status |= 0x80
            at = self.pc
            op = self.fetch()
            if op == 0x10FF:
                return s16(self.reg(0))
            self.execute(op, at)

    def execute(self, op, at):
        if op >= 0x4000:
            self.format1(op)
        elif op >= 0x3800:
            self.mpy_div(op)
        elif op >= 0x3000:
            self.ldcr_stcr(op)
        elif op >= 0x2000:
            self.format3(op)
        elif op >= 0x1000:
            self.format2(op)
        elif op >= 0x0800:
            self.shift(op)
        elif op >= 0x0400:
            self.format6(op)
        elif op >= 0x0200:
            self.format8(op)
        else:
            raise SimError("illegal opcode $%04X at $%04X" % (op, at))

    def format1(self, op):
        kind = op >> 12
        byte = bool(op & 0x1000)
        ts, s = (op >> 4) & 3, op & 15
        td, d = (op >> 10) & 3, (op >> 6) & 15
        sa = self.operand_addr(ts, s, byte)
        sv = self.read_op(sa, byte)
        da = self.operand_addr(td, d, byte)
        mask = 0xFF if byte else 0xFFFF
        sign = 0x80 if byte else 0x8000
        group = kind & 0xE
        if group == 0x8:  # C / CB
            dv = self.read_op(da, byte)
            self.compare(sv, dv, byte)
            if byte:
                self.set_bit(ST_OP, bin(sv & 0xFF).count("1") & 1)
            return
        if group == 0xC:  # MOV / MOVB
            self.write_op(da, sv, byte)
            self.lae(sv, byte)
            return
        dv = self.read_op(da, byte)
        if group == 0x4:  # SZC
            r = dv & ~sv & mask
        elif group == 0xE:  # SOC
            r = dv | sv
        elif group == 0xA:  # A
            total = dv + sv
            r = total & mask
            self.set_bit(ST_C, total > mask)
            self.set_bit(ST_OV, (sv & sign) == (dv & sign) and (r & sign) != (dv & sign))
        else:  # 0x6: S
            r = (dv - sv) & mask
            self.set_bit(ST_C, dv >= sv)
            self.set_bit(ST_OV, (sv & sign) != (dv & sign) and (r & sign) != (dv & sign))
        self.write_op(da, r, byte)
        self.lae(r, byte)

    def format2(self, op):
        code = op >> 8
        disp = s8(op & 0xFF)
        if code >= 0x1D:
            bit = (self.reg(12) >> 1) + disp
            if code == 0x1D:
                self.cru_write(bit, 1)
            elif code == 0x1E:
                self.cru_write(bit, 0)
            else:
                self.set_bit(ST_EQ, self.cru_read(bit))
            return
        st = self.st
        lgt, agt, eq = bool(st & ST_LGT), bool(st & ST_AGT), bool(st & ST_EQ)
        taken = {
            0x10: True,
            0x11: not agt and not eq,
            0x12: not lgt or eq,
            0x13: eq,
            0x14: lgt or eq,
            0x15: agt,
            0x16: not eq,
            0x17: not (st & ST_C),
            0x18: bool(st & ST_C),
            0x19: not (st & ST_OV),
            0x1A: not lgt and not eq,
            0x1B: lgt and not eq,
            0x1C: bool(st & ST_OP),
        }[code]
        if taken:
            self.pc = (self.pc + 2 * disp) & 0xFFFF

    def format3(self, op):
        code = (op >> 10) & 0xF
        if code == 0xB:
            raise SimError("XOP is not modelled (at $%04X)" % (self.pc - 2))
        sa = self.operand_addr((op >> 4) & 3, op & 15, False)
        sv = self.read_word(sa)
        d = (op >> 6) & 15
        dv = self.reg(d)
        if code == 0x8:  # COC
            self.set_bit(ST_EQ, (sv & dv) == sv)
        elif code == 0x9:  # CZC
            self.set_bit(ST_EQ, (sv & dv) == 0)
        else:  # XOR
            r = sv ^ dv
            self.set_reg(d, r)
            self.lae(r)

    def ldcr_stcr(self, op):
        count = (op >> 6) & 15 or 16
        byte = count <= 8
        addr = self.operand_addr((op >> 4) & 3, op & 15, byte)
        base = self.reg(12) >> 1
        if op < 0x3400:  # LDCR
            v = self.read_op(addr, byte)
            for i in range(count):
                self.cru_write(base + i, (v >> i) & 1)
            self.lae(v, byte)
        else:  # STCR
            v = 0
            for i in range(count):
                v |= self.cru_read(base + i) << i
            self.write_op(addr, v, byte)
            self.lae(v, byte)

    def mpy_div(self, op):
        sa = self.operand_addr((op >> 4) & 3, op & 15, False)
        sv = self.read_word(sa)
        d = (op >> 6) & 15
        if op < 0x3C00:
            p = self.reg(d) * sv
            self.set_reg(d, p >> 16)
            self.set_reg((d + 1) & 15, p)
            return
        hi = self.reg(d)
        if sv <= hi:
            self.st |= ST_OV
            return
        self.st &= ~ST_OV
        dividend = hi << 16 | self.reg((d + 1) & 15)
        self.set_reg(d, dividend // sv)
        self.set_reg((d + 1) & 15, dividend % sv)

    def shift(self, op):
        code = (op >> 8) & 3
        count = (op >> 4) & 15
        w = op & 15
        if count == 0:
            count = self.reg(0) & 15 or 16
        v = self.reg(w)
        carry = 0
        ov = False
        for _ in range(count):
            if code == 0:  # SRA
                carry = v & 1
                v = (v >> 1) | (v & 0x8000)
            elif code == 1:  # SRL
                carry = v & 1
                v >>= 1
            elif code == 2:  # SLA
                carry = (v >> 15) & 1
                nv = (v << 1) & 0xFFFF
                if (nv ^ v) & 0x8000:
                    ov = True
                v = nv
            else:  # SRC
                carry = v & 1
                v = (v >> 1) | (carry << 15)
        self.set_reg(w, v)
        self.lae(v)
        self.set_bit(ST_C, carry)
        if code == 2:
            self.set_bit(ST_OV, ov)

    def format6(self, op):
        code = (op >> 6) & 15
        t, r = (op >> 4) & 3, op & 15
        addr = self.operand_addr(t, r, False)
        if code == 0:  # BLWP
            new_wp = self.read_word(addr)
            new_pc = self.read_word(addr + 2)
            old_wp, old_pc = self.wp, self.pc
            self.wp = new_wp
            self.set_reg(13, old_wp)
            self.set_reg(14, old_pc)
            self.set_reg(15, self.st)
            self.pc = new_pc
            return
        if code == 1:  # B
            self.pc = addr
            return
        if code == 2:  # X
            self.execute(self.read_word(addr), addr)
            return
        if code == 10:  # BL
            self.set_reg(11, self.pc)
            self.pc = addr
            return
        if code == 3:  # CLR
            self.write_word(addr, 0)
            return
        if code == 12:  # SETO
            self.write_word(addr, 0xFFFF)
            return
        v = self.read_word(addr)
        if code == 11:  # SWPB
            self.write_word(addr, ((v << 8) | (v >> 8)) & 0xFFFF)
            return
        if code == 5:  # INV
            r = ~v & 0xFFFF
            self.write_word(addr, r)
            self.lae(r)
            return
        if code == 4:  # NEG
            r = (-v) & 0xFFFF
            self.write_word(addr, r)
            self.lae(r)
            self.set_bit(ST_OV, v == 0x8000)
            self.set_bit(ST_C, v == 0)
            return
        if code == 13:  # ABS
            self.lae(v)
            self.set_bit(ST_OV, v == 0x8000)
            if v & 0x8000:
                self.write_word(addr, (-v) & 0xFFFF)
            return
        delta = {6: 1, 7: 2, 8: -1, 9: -2}[code]
        total = v + delta
        r = total & 0xFFFF
        self.write_word(addr, r)
        self.lae(r)
        if delta > 0:
            self.set_bit(ST_C, total > 0xFFFF)
            self.set_bit(ST_OV, v & 0x8000 == 0 and r & 0x8000 != 0)
        else:
            self.set_bit(ST_C, v >= -delta)
            self.set_bit(ST_OV, v & 0x8000 != 0 and r & 0x8000 == 0)

    def format8(self, op):
        code = op & 0xFFE0
        r = op & 15
        if code == 0x0200:  # LI
            v = self.fetch()
            self.set_reg(r, v)
            self.lae(v)
        elif code == 0x0220:  # AI
            imm = self.fetch()
            v = self.reg(r)
            total = v + imm
            res = total & 0xFFFF
            self.set_reg(r, res)
            self.lae(res)
            self.set_bit(ST_C, total > 0xFFFF)
            self.set_bit(ST_OV, (imm & 0x8000) == (v & 0x8000) and (res & 0x8000) != (v & 0x8000))
        elif code == 0x0240:  # ANDI
            v = self.reg(r) & self.fetch()
            self.set_reg(r, v)
            self.lae(v)
        elif code == 0x0260:  # ORI
            v = self.reg(r) | self.fetch()
            self.set_reg(r, v)
            self.lae(v)
        elif code == 0x0280:  # CI
            self.compare(self.reg(r), self.fetch())
        elif code == 0x02A0:  # STWP
            self.set_reg(r, self.wp)
        elif code == 0x02C0:  # STST
            self.set_reg(r, self.st)
        elif code == 0x02E0:  # LWPI
            self.wp = self.fetch()
        elif code == 0x0300:  # LIMI
            self.fetch()
        elif code == 0x0380:  # RTWP
            self.st = self.reg(15)
            self.pc = self.reg(14)
            self.wp = self.reg(13)
        else:
            raise SimError("$%04X at $%04X is not modelled" % (op, self.pc - 2))


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("image")
    p.add_argument("--machine", choices=["flat", "ti994a"], default="flat")
    p.add_argument("--base", type=lambda v: int(v, 0), default=0x2000)
    p.add_argument("--max-steps", type=int, default=20000000)
    args = p.parse_args()
    with open(args.image, "rb") as f:
        image = f.read()
    try:
        sim = TMS9900Sim(image, args.machine, args.base, args.max_steps)
        print(sim.run())
    except SimError as e:
        print("error: %s" % e, file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
