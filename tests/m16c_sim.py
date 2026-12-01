"""Instruction-level simulator for the Renesas M16C/60 CPU core, written from the M16C/60 Software
Manual's opcode map and instruction descriptions.

Used by the m16c execution tests (tests/run_m16c_asm_tests.sh, tests/m16c_link_test.py): loads a
flat image at 0x400 and runs until the program reaches a jump to itself (the halt loop every rcc
program ends in), then prints R0 as a signed 16-bit value.

usage: m16c_sim.py image.bin [--base 0x400] [--regs] [--max-steps N]
"""
import sys

MEM_SIZE = 1 << 20
FLAG_C, FLAG_D, FLAG_Z, FLAG_S, FLAG_B, FLAG_O, FLAG_I, FLAG_U = (1 << i for i in range(8))

CONTROL = {1: "intbl", 2: "intbh", 3: "flg", 4: "isp", 5: "sp", 6: "sb", 7: "fb"}


class SimError(Exception):
    pass


def sext(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


class M16C:
    def __init__(self):
        self.mem = bytearray(MEM_SIZE)
        self.r = {"r0": 0, "r1": 0, "r2": 0, "r3": 0, "a0": 0, "a1": 0, "fb": 0, "sb": 0}
        self.usp = 0
        self.isp = 0
        self.flg = 0
        self.intb = 0
        self.pc = 0
        self.halted = False

    # --- memory -----------------------------------------------------------
    def rd(self, a, n):
        a &= MEM_SIZE - 1
        return int.from_bytes(self.mem[a:a + n], "little")

    def wr(self, a, n, v):
        a &= MEM_SIZE - 1
        self.mem[a:a + n] = (v & ((1 << (8 * n)) - 1)).to_bytes(n, "little")

    def fetch(self, n=1):
        v = self.rd(self.pc, n)
        self.pc = (self.pc + n) & (MEM_SIZE - 1)
        return v

    # --- registers ----------------------------------------------------------
    @property
    def sp(self):
        return self.usp if self.flg & FLAG_U else self.isp

    @sp.setter
    def sp(self, v):
        if self.flg & FLAG_U:
            self.usp = v & 0xFFFF
        else:
            self.isp = v & 0xFFFF

    def getreg(self, name):
        if name in self.r:
            return self.r[name]
        if name in ("r0l", "r0h", "r1l", "r1h"):
            w = self.r["r" + name[1]]
            return (w >> 8) & 0xFF if name[2] == "h" else w & 0xFF
        if name == "r2r0":
            return self.r["r2"] << 16 | self.r["r0"]
        if name == "r3r1":
            return self.r["r3"] << 16 | self.r["r1"]
        if name == "a1a0":
            return self.r["a1"] << 16 | self.r["a0"]
        raise SimError("bad register " + name)

    def setreg(self, name, v):
        if name in self.r:
            self.r[name] = v & 0xFFFF
        elif name in ("r0l", "r0h", "r1l", "r1h"):
            k = "r" + name[1]
            if name[2] == "h":
                self.r[k] = (self.r[k] & 0x00FF) | ((v & 0xFF) << 8)
            else:
                self.r[k] = (self.r[k] & 0xFF00) | (v & 0xFF)
        elif name in ("r2r0", "r3r1", "a1a0"):
            hi, lo = {"r2r0": ("r2", "r0"), "r3r1": ("r3", "r1"), "a1a0": ("a1", "a0")}[name]
            self.r[lo] = v & 0xFFFF
            self.r[hi] = (v >> 16) & 0xFFFF
        else:
            raise SimError("bad register " + name)

    def getcr(self, code):
        n = CONTROL.get(code)
        if n is None:
            raise SimError(f"bad control register code {code}")
        if n == "intbl":
            return self.intb & 0xFFFF
        if n == "intbh":
            return (self.intb >> 16) & 0xF
        if n == "flg":
            return self.flg
        if n == "isp":
            return self.isp
        if n == "sp":
            return self.sp
        return self.r[n]

    def setcr(self, code, v):
        n = CONTROL.get(code)
        if n is None:
            raise SimError(f"bad control register code {code}")
        v &= 0xFFFF
        if n == "intbl":
            self.intb = (self.intb & 0xF0000) | v
        elif n == "intbh":
            self.intb = (self.intb & 0xFFFF) | ((v & 0xF) << 16)
        elif n == "flg":
            self.flg = v & 0x70FF
        elif n == "isp":
            self.isp = v
        elif n == "sp":
            self.sp = v
        else:
            self.r[n] = v

    # --- flags ---------------------------------------------------------------
    def setf(self, mask, cond):
        if cond:
            self.flg |= mask
        else:
            self.flg &= ~mask

    def sz(self, v, bits):
        v &= (1 << bits) - 1
        self.setf(FLAG_Z, v == 0)
        self.setf(FLAG_S, v >> (bits - 1))

    def cond(self, c):
        C, Z, S, O = (bool(self.flg & f) for f in (FLAG_C, FLAG_Z, FLAG_S, FLAG_O))
        table = {0: C, 1: C and not Z, 2: Z, 3: S, 4: not C, 5: not (C and not Z), 6: not Z, 7: not S,
                 8: (S ^ O) or Z, 9: O, 10: not (S ^ O), 12: not ((S ^ O) or Z), 13: not O, 14: S ^ O}
        if c not in table:
            raise SimError(f"undefined condition {c}")
        return table[c]

    # --- operands ------------------------------------------------------------
    # An operand is ("reg", name) or ("mem", address); `size` is 1 or 2 bytes.
    def gen(self, code, size, dsp20=False):
        if code < 4:
            names = ["r0l", "r0h", "r1l", "r1h"] if size == 1 else ["r0", "r1", "r2", "r3"]
            return ("reg", names[code])
        if code == 4:
            return ("reg", "a0")
        if code == 5:
            return ("reg", "a1")
        if code == 6:
            return ("mem", self.r["a0"])
        if code == 7:
            return ("mem", self.r["a1"])
        if code == 8:
            return ("mem", self.r["a0"] + self.fetch(1))
        if code == 9:
            return ("mem", self.r["a1"] + self.fetch(1))
        if code == 10:
            return ("mem", self.r["sb"] + self.fetch(1))
        if code == 11:
            return ("mem", self.r["fb"] + sext(self.fetch(1), 8))
        if code == 12:
            return ("mem", self.r["a0"] + self.fetch(3 if dsp20 else 2))
        if code == 13:
            return ("mem", self.r["a1"] + self.fetch(3 if dsp20 else 2))
        if code == 14:
            return ("mem", self.r["sb"] + self.fetch(2))
        return ("mem", self.fetch(2))

    def dest3(self, code):
        return {3: lambda: ("reg", "r0h"), 4: lambda: ("reg", "r0l"),
                5: lambda: ("mem", self.r["sb"] + self.fetch(1)),
                6: lambda: ("mem", self.r["fb"] + sext(self.fetch(1), 8)),
                7: lambda: ("mem", self.fetch(2))}[code]()

    def src2(self, code, other):
        if code == 0:
            return ("reg", other)
        return self.dest3(code + 4)

    def get(self, op, size):
        if op[0] == "reg":
            v = self.getreg(op[1])
            return v & (0xFF if size == 1 else 0xFFFF)
        return self.rd(op[1], size)

    def put(self, op, size, v):
        if op[0] == "reg":
            if size == 1 and op[1] in ("a0", "a1"):
                self.setreg(op[1], v & 0xFF)
            elif size == 4 and op[1] in ("r0", "r1", "a0"):
                self.setreg({"r0": "r2r0", "r1": "r3r1", "a0": "a1a0"}[op[1]], v)
            elif size == 2 and op[1] in ("r0l", "r1l"):
                self.setreg("r" + op[1][1], v)
            else:
                self.setreg(op[1], v)
        else:
            self.wr(op[1], size, v)

    # --- arithmetic helpers ---------------------------------------------------
    def add(self, a, b, carry, size):
        bits = 8 * size
        mask = (1 << bits) - 1
        r = (a & mask) + (b & mask) + carry
        sr = sext(a, bits) + sext(b, bits) + carry
        self.setf(FLAG_C, r > mask)
        self.setf(FLAG_O, sr < -(1 << (bits - 1)) or sr >= (1 << (bits - 1)))
        self.sz(r, bits)
        return r & mask

    def sub(self, a, b, borrow, size):
        bits = 8 * size
        mask = (1 << bits) - 1
        r = (a & mask) - (b & mask) - borrow
        sr = sext(a, bits) - sext(b, bits) - borrow
        self.setf(FLAG_C, r >= 0)
        self.setf(FLAG_O, sr < -(1 << (bits - 1)) or sr >= (1 << (bits - 1)))
        self.sz(r, bits)
        return r & mask

    def shift(self, v, count, size, kind):
        bits = 8 * size
        mask = (1 << bits) - 1
        msb = 1 << (bits - 1)
        c = self.flg & FLAG_C and 1
        while count > 0:
            out = 1 if v & msb else 0
            if kind == "rot":
                v = ((v << 1) | out) & mask
            else:
                v = (v << 1) & mask
            c = out
            count -= 1
        while count < 0:
            out = v & 1
            if kind == "rot":
                v = (v >> 1) | (out << (bits - 1))
            elif kind == "sha":
                v = (v >> 1) | (v & msb)
            else:
                v >>= 1
            c = out
            count += 1
        self.setf(FLAG_C, c)
        self.sz(v, bits)
        return v

    # --- stack -------------------------------------------------------------
    def push(self, n, v):
        self.sp = self.sp - n
        self.wr(self.sp, n, v)

    def pop(self, n):
        v = self.rd(self.sp, n)
        self.sp = self.sp + n
        return v

    def interrupt(self, vector_addr, clear_u):
        flg = self.flg
        self.flg &= ~(FLAG_I | FLAG_D)
        if clear_u:
            self.flg &= ~FLAG_U
        self.push(1, ((self.pc >> 16) & 0xF) << 4 | ((flg >> 12) & 0xF))
        self.push(1, flg & 0xFF)
        self.push(2, self.pc & 0xFFFF)
        self.pc = self.rd(vector_addr, 3) & 0xFFFFF

    # --- execution ------------------------------------------------------------
    def bit(self, code):
        """Decodes a bit operand: returns (op, bitmask) where op addresses a byte or word."""
        if code < 6:
            reg = ["r0", "r1", "r2", "r3", "a0", "a1"][code]
            b = self.fetch(1) & 0xF
            return ("reg", reg), 1 << b, 2
        if code in (6, 7):
            addr = self.r["a0" if code == 6 else "a1"]
        elif code in (8, 9):
            addr = self.r["a0" if code == 8 else "a1"] + self.fetch(1)
        elif code == 10:
            addr = self.r["sb"] * 8 + self.fetch(1)
        elif code == 11:
            addr = self.r["fb"] * 8 + sext(self.fetch(1), 8)
        elif code in (12, 13):
            addr = self.r["a0" if code == 12 else "a1"] + self.fetch(2)
        elif code == 14:
            addr = self.r["sb"] * 8 + self.fetch(2)
        else:
            addr = self.fetch(2)
        return ("mem", (addr >> 3) & (MEM_SIZE - 1)), 1 << (addr & 7), 1

    def step(self):
        at = self.pc
        b0 = self.fetch()
        hi, lo = b0 >> 4, b0 & 0xF

        if b0 == 0x00:
            self.interrupt(0xFFFE4, True)
            return
        if b0 == 0x04:
            return
        if b0 < 0x08:  # MOV.B:S R0L/R0H,dest
            src = "r0h" if b0 & 4 else "r0l"
            d = self.src2(b0 & 3, None)
            v = self.getreg(src)
            self.put(d, 1, v)
            self.sz(v, 8)
            return
        if b0 < 0x10:  # MOV.B:S src,R0L/R0H
            d = 1 if b0 & 4 else 0
            s = self.src2(b0 & 3, "r0l" if d else "r0h")
            v = self.get(s, 1)
            self.setreg("r0h" if d else "r0l", v)
            self.sz(v, 8)
            return
        if 0x10 <= b0 < 0x40:
            d = 1 if b0 & 4 else 0
            dreg = "r0h" if d else "r0l"
            kind = (b0 >> 3) & 7  # 2 AND, 3 OR, 4 ADD, 5 SUB, 6 MOV->An, 7 CMP
            if kind == 6:
                s = self.src2(b0 & 3, "r0l" if d else "r0h")
                v = self.get(s, 1)
                self.setreg("a1" if d else "a0", v)
                self.sz(v, 8)
                return
            s = self.src2(b0 & 3, "r0l" if d else "r0h")
            a, b = self.get(s, 1), self.getreg(dreg)
            if kind == 2:
                r = a & b
                self.sz(r, 8)
            elif kind == 3:
                r = a | b
                self.sz(r, 8)
            elif kind == 4:
                r = self.add(b, a, 0, 1)
            elif kind == 5:
                r = self.sub(b, a, 0, 1)
            else:
                self.sub(b, a, 0, 1)
                return
            self.setreg(dreg, r)
            return
        if 0x40 <= b0 < 0x60:  # BCLR/BSET/BNOT/BTST:S bit,base:11[SB]
            addr = self.r["sb"] + self.fetch(1)
            mask = 1 << (b0 & 7)
            v = self.rd(addr, 1)
            k = (b0 >> 3) & 3
            if k == 0:
                self.wr(addr, 1, v & ~mask)
            elif k == 1:
                self.wr(addr, 1, v | mask)
            elif k == 2:
                self.wr(addr, 1, v ^ mask)
            else:
                self.setf(FLAG_Z, not v & mask)
                self.setf(FLAG_C, v & mask)
            return
        if 0x60 <= b0 < 0x68:  # JMP.S
            self.pc = at + 2 + (b0 & 7)
            return
        if 0x68 <= b0 < 0x70:  # Jcnd (short conditions)
            d = sext(self.fetch(1), 8)
            if self.cond(b0 & 7):
                self.pc = at + 1 + d
            return
        if b0 in (0x70, 0x71, 0x78, 0x79):  # MULU/MUL.size:G src,dest
            size = 2 if b0 & 1 else 1
            b1 = self.fetch()
            s = self.gen(b1 >> 4, size)
            d = self.gen(b1 & 0xF, size)
            a, b = self.get(s, size), self.get(d, size)
            if b0 >= 0x78:
                a, b = sext(a, 8 * size), sext(b, 8 * size)
            self.put(d, 2 * size, a * b)
            return
        if b0 in (0x72, 0x73):  # MOV.size:G src,dest
            size = 2 if b0 & 1 else 1
            b1 = self.fetch()
            s = self.gen(b1 >> 4, size)
            d = self.gen(b1 & 0xF, size)
            v = self.get(s, size)
            self.put(d, size, v)
            self.sz(v, 8 * size)
            return
        if b0 in (0x74, 0x75):
            return self.group74(at, 2 if b0 & 1 else 1)
        if b0 in (0x76, 0x77):
            return self.group76(2 if b0 & 1 else 1)
        if b0 in (0x7A, 0x7B):
            size = 2 if b0 & 1 else 1
            b1 = self.fetch()
            if b1 & 0x80:
                cr = (b1 >> 4) & 7
                op = self.gen(b1 & 0xF, 2)
                if b0 == 0x7A:  # LDC src,dest
                    self.setcr(cr, self.get(op, 2))
                else:  # STC src,dest
                    self.put(op, 2, self.getcr(cr))
                return
            if b1 & 0x40:
                raise SimError(f"undefined opcode {b0:02x} {b1:02x} at {at:05x}")
            s = self.gen((b1 >> 4) & 3, size)
            d = self.gen(b1 & 0xF, size)
            a, b = self.get(s, size), self.get(d, size)
            self.put(d, size, a)
            self.put(s, size, b)
            return
        if b0 in (0x7C, 0x7D):
            return self.group7c(at, 2 if b0 & 1 else 1, b0)
        if b0 == 0x7E:
            return self.group7e()
        if b0 in (0x80, 0x81, 0x88, 0x89, 0x90, 0x91, 0x98, 0x99, 0xA0, 0xA1, 0xA8, 0xA9, 0xB0, 0xB1, 0xB8, 0xB9,
                  0xC0, 0xC1):
            size = 2 if b0 & 1 else 1
            b1 = self.fetch()
            s = self.gen(b1 >> 4, size)
            d = self.gen(b1 & 0xF, size)
            a, b = self.get(s, size), self.get(d, size)
            self.alu(b0 & 0xFE, a, b, d, size)
            return
        if hi == 0x8 and lo in (3, 4, 5, 6, 7, 0xB, 0xC, 0xD, 0xE, 0xF):  # ADD/SUB.B:S #IMM8,dest
            imm = self.fetch(1)
            d = self.dest3(lo & 7)
            v = self.get(d, 1)
            self.put(d, 1, self.add(v, imm, 0, 1) if lo < 8 else self.sub(v, imm, 0, 1))
            return
        if b0 in (0x82, 0x8A):
            self.push(1, self.getreg("r0h" if b0 & 8 else "r0l"))
            return
        if b0 in (0x92, 0x9A):
            self.setreg("r0h" if b0 & 8 else "r0l", self.pop(1))
            return
        if hi == 0x9:  # AND/OR.B:S #IMM8,dest
            imm = self.fetch(1)
            d = self.dest3(lo & 7)
            v = self.get(d, 1)
            r = v & imm if lo < 8 else v | imm
            self.put(d, 1, r)
            self.sz(r, 8)
            return
        if b0 in (0xA2, 0xAA):  # MOV.W:S #IMM16,A0/A1
            v = self.fetch(2)
            self.setreg("a1" if b0 & 8 else "a0", v)
            self.sz(v, 16)
            return
        if hi == 0xA:  # INC.B/DEC.B dest
            d = self.dest3(lo & 7)
            r = (self.get(d, 1) + (1 if lo < 8 else -1)) & 0xFF
            self.put(d, 1, r)
            self.sz(r, 8)
            return
        if b0 in (0xB2, 0xBA, 0xF2, 0xFA):  # INC.W/DEC.W A0/A1
            reg = "a1" if b0 & 8 else "a0"
            r = (self.getreg(reg) + (1 if b0 < 0xF0 else -1)) & 0xFFFF
            self.setreg(reg, r)
            self.sz(r, 16)
            return
        if hi == 0xB:  # MOV.B:Z #0,dest / NOT.B:S dest
            d = self.dest3(lo & 7)
            r = 0 if lo < 8 else (~self.get(d, 1)) & 0xFF
            self.put(d, 1, r)
            self.sz(r, 8)
            return
        if b0 in (0xC2, 0xCA):
            self.push(2, self.getreg("a1" if b0 & 8 else "a0"))
            return
        if b0 in (0xD2, 0xDA):
            self.setreg("a1" if b0 & 8 else "a0", self.pop(2))
            return
        if b0 in (0xC8, 0xC9, 0xD0, 0xD1, 0xD8, 0xD9):  # ADD/CMP/MOV.size:Q #IMM4,dest
            size = 2 if b0 & 1 else 1
            b1 = self.fetch()
            imm = sext(b1 >> 4, 4)
            d = self.gen(b1 & 0xF, size)
            if b0 <= 0xC9:
                self.put(d, size, self.add(self.get(d, size), imm, 0, size))
            elif b0 <= 0xD1:
                self.sub(self.get(d, size), imm, 0, size)
            else:
                self.put(d, size, imm)
                self.sz(imm, 8 * size)
            return
        if hi == 0xC and lo in (3, 4, 5, 6, 7):  # MOV.B:S #IMM8,dest
            imm = self.fetch(1)
            d = self.dest3(lo)
            self.put(d, 1, imm)
            self.sz(imm, 8)
            return
        if hi in (0xC, 0xD) and lo >= 0xB:  # STZ (CB..CF), STZX (DB..DF)
            imm1 = self.fetch(1)
            d = self.dest3(lo & 7)
            if hi == 0xD:
                imm2 = self.fetch(1)
                self.put(d, 1, imm1 if self.flg & FLAG_Z else imm2)
            elif self.flg & FLAG_Z:
                self.put(d, 1, imm1)
            return
        if hi == 0xD and lo in (3, 4, 5, 6, 7):  # STNZ
            imm = self.fetch(1)
            d = self.dest3(lo)
            if not self.flg & FLAG_Z:
                self.put(d, 1, imm)
            return
        if b0 in (0xE0, 0xE1, 0xE8, 0xE9, 0xF0, 0xF1):  # ROT/SHL/SHA.size #IMM4,dest
            size = 2 if b0 & 1 else 1
            b1 = self.fetch()
            n = b1 >> 4
            count = 7 - n if n >= 8 else n + 1
            d = self.gen(b1 & 0xF, size)
            kind = {0xE0: "rot", 0xE8: "shl", 0xF0: "sha"}[b0 & 0xFE]
            self.put(d, size, self.shift(self.get(d, size), count, size, kind))
            return
        if b0 in (0xE2, 0xEA):  # MOV.B:S #IMM8,A0/A1
            v = self.fetch(1)
            self.setreg("a1" if b0 & 8 else "a0", v)
            self.sz(v, 8)
            return
        if hi == 0xE and lo in (3, 4, 5, 6, 7):  # CMP.B:S #IMM8,dest
            imm = self.fetch(1)
            d = self.dest3(lo)
            self.sub(self.get(d, 1), imm, 0, 1)
            return
        if b0 == 0xEB:
            return self.groupEB(at)
        if b0 == 0xEC:  # PUSHM
            mask = self.fetch(1)
            order = ["fb", "sb", "a1", "a0", "r3", "r2", "r1", "r0"]
            for i in range(8):
                if mask & (1 << i):
                    self.push(2, self.r[order[i]])
            return
        if b0 == 0xED:  # POPM
            mask = self.fetch(1)
            order = ["r0", "r1", "r2", "r3", "a0", "a1", "sb", "fb"]
            for i in range(8):
                if mask & (1 << i):
                    self.r[order[i]] = self.pop(2)
            return
        if b0 in (0xEE, 0xEF):  # JMPS/JSRS #IMM8
            n = self.fetch(1)
            target = 0xF0000 | self.rd(0xFFFFE - 2 * n, 2)
            if b0 == 0xEF:
                self.push(3, self.pc)
            self.pc = target
            return
        if b0 == 0xF3:  # RTS
            self.pc = self.pop(3) & 0xFFFFF
            return
        if b0 in (0xF4, 0xF5):  # JMP.W / JSR.W
            d = sext(self.fetch(2), 16)
            if b0 == 0xF5:
                self.push(3, self.pc)
            self.pc = (at + 1 + d) & 0xFFFFF
            return
        if b0 == 0xF6:  # INTO
            if self.flg & FLAG_O:
                self.interrupt(0xFFFE0, True)
            return
        if b0 in (0xF8, 0xF9):  # ADJNZ.size #IMM,dest,label
            size = 2 if b0 & 1 else 1
            b1 = self.fetch()
            d = self.gen(b1 & 0xF, size)
            v = (self.get(d, size) + sext(b1 >> 4, 4)) & ((1 << (8 * size)) - 1)
            self.put(d, size, v)
            disp = sext(self.fetch(1), 8)
            if v != 0:
                self.pc = at + 2 + disp
            return
        if b0 == 0xFB:  # REIT
            pcl = self.pop(2)
            fl = self.pop(1)
            top = self.pop(1)
            self.flg = fl | ((top & 0xF) << 12)
            self.pc = pcl | ((top >> 4) << 16)
            return
        if b0 in (0xFC, 0xFD):  # JMP.A / JSR.A
            t = self.fetch(3) & 0xFFFFF
            if b0 == 0xFD:
                self.push(3, self.pc)
            self.pc = t
            return
        if b0 == 0xFE:  # JMP.B
            d = sext(self.fetch(1), 8)
            self.pc = (at + 1 + d) & 0xFFFFF
            if self.pc == at:
                self.halted = True
            return
        if b0 == 0xFF:  # UND
            self.interrupt(0xFFFDC, True)
            return
        raise SimError(f"undefined opcode {b0:02x} at {at:05x}")

    def alu(self, op, a, b, d, size):
        """op is the :G src,dest opcode with w cleared; a = src value, b = dest value."""
        bits = 8 * size
        if op == 0x80:  # TST
            self.sz(a & b, bits)
        elif op == 0x88:
            r = a ^ b
            self.put(d, size, r)
            self.sz(r, bits)
        elif op == 0x90:
            r = a & b
            self.put(d, size, r)
            self.sz(r, bits)
        elif op == 0x98:
            r = a | b
            self.put(d, size, r)
            self.sz(r, bits)
        elif op == 0xA0:
            self.put(d, size, self.add(b, a, 0, size))
        elif op == 0xA8:
            self.put(d, size, self.sub(b, a, 0, size))
        elif op == 0xB0:
            self.put(d, size, self.add(b, a, 1 if self.flg & FLAG_C else 0, size))
        elif op == 0xB8:
            self.put(d, size, self.sub(b, a, 0 if self.flg & FLAG_C else 1, size))
        elif op == 0xC0:
            self.sub(b, a, 0, size)

    def group74(self, at, size):
        b1 = self.fetch()
        sub, code = b1 >> 4, b1 & 0xF
        bits = 8 * size
        if sub in (0, 1, 2):  # STE src,abs20 / dsp:20[A0] / [A1A0]
            s = self.gen(code, size)
            v = self.get(s, size)
            if sub == 0:
                addr = self.fetch(3)
            elif sub == 1:
                addr = self.fetch(3) + self.r["a0"]
            else:
                addr = self.getreg("a1a0")
            self.wr(addr & 0xFFFFF, size, v)
            self.sz(v, bits)
        elif sub == 3:  # MOV src,dsp:8[SP]
            s = self.gen(code, size)
            v = self.get(s, size)
            disp = sext(self.fetch(1), 8)
            self.wr(self.sp + disp, size, v)
            self.sz(v, bits)
        elif sub == 4:  # PUSH.size:G src
            v = self.get(self.gen(code, size), size)
            self.push(size, v)
        elif sub == 5:  # NEG
            d = self.gen(code, size)
            v = self.get(d, size)
            r = self.sub(0, v, 0, size)
            self.setf(FLAG_C, r == 0)
            self.put(d, size, r)
        elif sub == 6 or sub == 0xE or sub == 0xF:  # ROT/SHL/SHA by R1H
            d = self.gen(code, size)
            count = sext(self.getreg("r1h"), 8)
            kind = {6: "rot", 0xE: "shl", 0xF: "sha"}[sub]
            self.put(d, size, self.shift(self.get(d, size), count, size, kind))
        elif sub == 7:  # NOT.size:G
            d = self.gen(code, size)
            r = (~self.get(d, size)) & ((1 << bits) - 1)
            self.put(d, size, r)
            self.sz(r, bits)
        elif sub in (8, 9, 0xA):  # LDE
            d = self.gen(code, size)
            if sub == 8:
                addr = self.fetch(3)
            elif sub == 9:
                addr = self.fetch(3) + self.r["a0"]
            else:
                addr = self.getreg("a1a0")
            v = self.rd(addr & 0xFFFFF, size)
            self.put(d, size, v)
            self.sz(v, bits)
        elif sub == 0xB:  # MOV dsp:8[SP],dest
            d = self.gen(code, size)
            disp = sext(self.fetch(1), 8)
            v = self.rd(self.sp + disp, size)
            self.put(d, size, v)
            self.sz(v, bits)
        elif sub == 0xC:  # MOV.size:G #IMM,dest
            d = self.gen(code, size)
            v = self.fetch(size)
            self.put(d, size, v)
            self.sz(v, bits)
        elif sub == 0xD:  # POP.size:G
            d = self.gen(code, size)
            self.put(d, size, self.pop(size))

    def group76(self, size):
        b1 = self.fetch()
        sub, code = b1 >> 4, b1 & 0xF
        bits = 8 * size
        mask = (1 << bits) - 1
        if sub <= 8:  # TST/XOR/AND/OR/ADD/SUB/ADC/SBB/CMP #IMM,dest
            d = self.gen(code, size)
            imm = self.fetch(size)
            op = [0x80, 0x88, 0x90, 0x98, 0xA0, 0xA8, 0xB0, 0xB8, 0xC0][sub]
            self.alu(op, imm, self.get(d, size), d, size)
        elif sub in (9, 0xC, 0xD):  # DIVX/DIVU/DIV src
            s = self.gen(code, size)
            self.divide(self.get(s, size), size, signed=sub != 0xC, x=sub == 9)
        elif sub in (0xA, 0xB):  # ROLC/RORC
            d = self.gen(code, size)
            v = self.get(d, size)
            c = 1 if self.flg & FLAG_C else 0
            if sub == 0xA:
                out = v >> (bits - 1)
                r = ((v << 1) | c) & mask
            else:
                out = v & 1
                r = (v >> 1) | (c << (bits - 1))
            self.put(d, size, r)
            self.setf(FLAG_C, out)
            self.sz(r, bits)
        elif sub == 0xE:  # ADCF
            d = self.gen(code, size)
            self.put(d, size, self.add(self.get(d, size), 0, 1 if self.flg & FLAG_C else 0, size))
        else:  # ABS
            d = self.gen(code, size)
            v = sext(self.get(d, size), bits)
            r = abs(v)
            self.setf(FLAG_O, r >= (1 << (bits - 1)))
            self.sz(r, bits)
            self.put(d, size, r)

    def divide(self, divisor, size, signed, x=False):
        bits = 8 * size
        dividend = self.getreg("r2r0") if size == 2 else self.r["r0"]
        if signed:
            divisor = sext(divisor, bits)
            dividend = sext(dividend, 2 * bits)
        if divisor == 0:
            self.setf(FLAG_O, True)
            return
        q = abs(dividend) // abs(divisor)
        if (dividend < 0) != (divisor < 0):
            q = -q
        rem = dividend - q * divisor
        if x and rem != 0 and (rem < 0) != (divisor < 0):
            q -= 1
            rem += divisor
        lim_lo, lim_hi = (-(1 << (bits - 1)), (1 << (bits - 1)) - 1) if signed else (0, (1 << bits) - 1)
        self.setf(FLAG_O, not lim_lo <= q <= lim_hi)
        if size == 2:
            self.setreg("r0", q)
            self.setreg("r2", rem)
        else:
            self.setreg("r0l", q)
            self.setreg("r0h", rem)

    def group7c(self, at, size, b0):
        b1 = self.fetch()
        sub, code = b1 >> 4, b1 & 0xF
        bits = 8 * size
        if b0 == 0x7C and sub in (0, 1, 2, 3, 8, 9, 0xA, 0xB):  # MOVdir
            hl = sub & 3
            if sub < 8:
                s = self.gen(code, 1)
                a, b = self.getreg("r0l"), self.get(s, 1)
            else:
                dop = self.gen(code, 1)
                a, b = self.get(dop, 1), self.getreg("r0l")
            if hl == 0:
                r = (a & 0xF0) | (b & 0x0F)
            elif hl == 1:
                r = (a & 0xF0) | ((b >> 4) & 0x0F)
            elif hl == 2:
                r = (a & 0x0F) | ((b & 0x0F) << 4)
            else:
                r = (a & 0x0F) | (b & 0xF0)
            if sub < 8:
                self.setreg("r0l", r)
            else:
                self.put(dop, 1, r)
            return
        if b0 == 0x7D and sub in (0, 1, 2, 3):  # JMPI/JSRI
            w = sub >= 2
            if not w and code < 6:
                reg = {0: "r2r0", 1: "r3r1", 4: "a1a0"}.get(code)
                if reg is None:
                    raise SimError(f"bad JMPI.A/JSRI.A register code {code} at {at:05x}")
                t = self.getreg(reg) & 0xFFFFF
            else:
                op = self.gen(code, 2, dsp20=True)
                t = self.get(op, 2) if w else (self.rd(op[1], 3) if op[0] == "mem" else 0)
                if w:
                    t = (at + sext(t, 16)) & 0xFFFFF
            if sub & 1:
                self.push(3, self.pc)
            self.pc = t & 0xFFFFF
            return
        if sub in (4, 5):  # MULU/MUL #IMM,dest
            d = self.gen(code, size)
            imm = self.fetch(size)
            a = self.get(d, size)
            if sub == 5:
                a, imm = sext(a, bits), sext(imm, bits)
            self.put(d, 2 * size, a * imm)
            return
        if b0 == 0x7C and sub == 6:  # EXTS.B
            d = self.gen(code, 1)
            v = sext(self.get(d, 1), 8)
            self.put(d if d[0] == "mem" else d, 2, v & 0xFFFF)
            self.sz(v, 16)
            return
        if b0 == 0x7C and sub == 0xC:  # STC PC,dest
            d = self.gen(code, 2)
            if d[0] == "mem":
                self.wr(d[1], 3, at)
            else:
                self.put(d, 2, at)
            return
        if b0 == 0x7D and sub == 9:  # PUSHA
            op = self.gen(code, 2)
            self.push(2, op[1])
            return
        if b0 == 0x7D and sub == 0xA:  # LDIPL
            self.flg = (self.flg & ~0x7000) | ((code & 7) << 12)
            return
        if b0 == 0x7D and sub == 0xB:  # ADD.B:Q #IMM,SP
            self.sp = self.sp + sext(code, 4)
            return
        if b0 == 0x7D and sub == 0xC:  # Jcnd (long conditions)
            d = sext(self.fetch(1), 8)
            if self.cond(code):
                self.pc = at + 2 + d
            return
        if b0 == 0x7D and sub == 0xD:  # BMcnd C
            self.setf(FLAG_C, self.cond(code))
            return
        if sub == 0xE:
            if code in (0, 1, 3):  # DIVU/DIV/DIVX #IMM
                self.divide(self.fetch(size), size, signed=code != 0, x=code == 3)
            elif code == 2:  # PUSH #IMM
                self.push(size, self.fetch(size))
            elif code in (4, 5, 6, 7, 0xC, 0xD, 0xE, 0xF):  # decimal
                src = self.fetch(size) if code & 8 else self.getreg("r1" if size == 2 else "r0h")
                dst = self.getreg("r0" if size == 2 else "r0l")
                digits = 4 if size == 2 else 2
                to_int = lambda v: sum(((v >> (4 * i)) & 0xF) * 10 ** i for i in range(digits))
                k = code & 3  # 0 DADD, 1 DSUB, 2 DADC, 3 DSBB
                c = 1 if self.flg & FLAG_C else 0
                lim = 10 ** digits
                if k in (0, 2):
                    res = to_int(dst) + to_int(src) + (c if k == 2 else 0)
                    carry = res >= lim
                    res %= lim
                else:
                    res = to_int(dst) - to_int(src) - ((1 - c) if k == 3 else 0)
                    carry = res >= 0
                    res %= lim
                bcd = sum((res // 10 ** i % 10) << (4 * i) for i in range(digits))
                self.setreg("r0" if size == 2 else "r0l", bcd)
                self.setf(FLAG_C, carry)
                self.sz(bcd, bits)
            elif code in (8, 9):  # SMOVF/SMOVB
                step = size if code == 8 else -size
                while self.r["r3"]:
                    src = self.r["a0"] | ((self.getreg("r1h") & 0xF) << 16)
                    self.wr(self.r["a1"], size, self.rd(src, size))
                    src += step
                    self.r["a0"] = src & 0xFFFF
                    self.setreg("r1h", (src >> 16) & 0xF)
                    self.r["a1"] = (self.r["a1"] + step) & 0xFFFF
                    self.r["r3"] = (self.r["r3"] - 1) & 0xFFFF
            elif code == 0xA:  # SSTR
                while self.r["r3"]:
                    self.wr(self.r["a1"], size, self.getreg("r0" if size == 2 else "r0l"))
                    self.r["a1"] = (self.r["a1"] + size) & 0xFFFF
                    self.r["r3"] = (self.r["r3"] - 1) & 0xFFFF
            elif code == 0xB:  # ADD.size:G #IMM,SP
                self.sp = self.sp + sext(self.fetch(size), bits)
            return
        if sub == 0xF:
            if code == 2 and b0 == 0x7C:  # ENTER
                n = self.fetch(1)
                self.push(2, self.r["fb"])
                self.r["fb"] = self.sp
                self.sp = self.sp - n
            elif code == 2:  # EXITD
                self.sp = self.r["fb"]
                self.r["fb"] = self.pop(2)
                self.pc = self.pop(3) & 0xFFFFF
            elif code == 3 and b0 == 0x7C:  # EXTS.W R0
                v = sext(self.r["r0"], 16)
                self.setreg("r2r0", v & 0xFFFFFFFF)
                self.sz(v, 16)
            elif code == 3:  # WAIT
                pass
            elif code == 1:  # RMPA
                acc = sext(self.getreg("r2r0"), 32) if size == 2 else sext(self.r["r0"], 16)
                while self.r["r3"]:
                    acc += sext(self.rd(self.r["a0"], size), bits) * sext(self.rd(self.r["a1"], size), bits)
                    self.r["a0"] = (self.r["a0"] + size) & 0xFFFF
                    self.r["a1"] = (self.r["a1"] + size) & 0xFFFF
                    self.r["r3"] = (self.r["r3"] - 1) & 0xFFFF
                if size == 2:
                    self.setreg("r2r0", acc & 0xFFFFFFFF)
                else:
                    self.r["r0"] = acc & 0xFFFF
            else:
                raise SimError(f"unsupported 7C/7D F{code:x} at {at:05x}")
            return
        raise SimError(f"undefined opcode {b0:02x} {b1:02x} at {at:05x}")

    def group7e(self):
        b1 = self.fetch()
        sub, code = b1 >> 4, b1 & 0xF
        op, mask, size = self.bit(code)
        v = self.get(op, size)
        bit = 1 if v & mask else 0
        c = 1 if self.flg & FLAG_C else 0
        if sub == 0x0:  # BTSTC
            self.setf(FLAG_Z, not bit)
            self.setf(FLAG_C, bit)
            self.put(op, size, v & ~mask)
        elif sub == 0x1:  # BTSTS
            self.setf(FLAG_Z, not bit)
            self.setf(FLAG_C, bit)
            self.put(op, size, v | mask)
        elif sub == 0x2:  # BMcnd dest
            cb = self.fetch(1)
            m = {0x00: 0, 0x01: 1, 0x02: 2, 0x03: 3, 0x04: 8, 0x05: 9, 0x06: 10, 0xF8: 4, 0xF9: 5, 0xFA: 6,
                 0xFB: 7, 0xFC: 12, 0xFD: 13, 0xFE: 14}
            if cb not in m:
                raise SimError(f"bad BMcnd condition byte {cb:02x}")
            self.put(op, size, (v | mask) if self.cond(m[cb]) else (v & ~mask))
        elif sub == 0x3:  # BNTST
            self.setf(FLAG_Z, bit)
            self.setf(FLAG_C, not bit)
        elif sub in (0x4, 0x5, 0x6, 0x7, 0xC, 0xD):
            b = bit if sub in (0x4, 0x6, 0xC) else 1 - bit
            r = {0x4: b & c, 0x5: b & c, 0x6: b | c, 0x7: b | c, 0xC: b ^ c, 0xD: b ^ c}[sub]
            self.setf(FLAG_C, r)
        elif sub == 0x8:
            self.put(op, size, v & ~mask)
        elif sub == 0x9:
            self.put(op, size, v | mask)
        elif sub == 0xA:
            self.put(op, size, v ^ mask)
        elif sub == 0xB:  # BTST
            self.setf(FLAG_Z, not bit)
            self.setf(FLAG_C, bit)
        else:
            raise SimError(f"undefined bit opcode 7e {b1:02x}")

    def groupEB(self, at):
        b1 = self.fetch()
        hi, lo = b1 >> 4, b1 & 0xF
        if hi >= 0xC:  # INT #imm
            n = b1 & 0x3F
            self.interrupt(self.intb + 4 * n, n < 32)
            return
        if hi < 8:
            reg = hi & 7
            if lo == 0:
                self.setcr(reg, self.fetch(2))
            elif lo == 1 and hi in (0, 1, 2, 3):  # SHL.L/SHA.L R1H,dest
                dname = "r3r1" if hi & 1 else "r2r0"
                count = sext(self.getreg("r1h"), 8)
                self.setreg(dname, self.shift(self.getreg(dname), count, 4, "sha" if hi & 2 else "shl"))
            elif lo == 2:
                self.push(2, self.getcr(reg))
            elif lo == 3:
                self.setcr(reg, self.pop(2))
            elif lo in (4, 5):  # FSET/FCLR
                self.setf(1 << reg, lo == 4)
            elif lo >= 8:  # MOVA
                op = self.gen(lo, 2)
                self.setreg(["r0", "r1", "r2", "r3", "a0", "a1"][reg], op[1])
            else:
                raise SimError(f"undefined opcode eb {b1:02x} at {at:05x}")
            return
        # SHL.L/SHA.L #IMM,dest
        dname = "r3r1" if hi & 1 else "r2r0"
        count = 7 - lo if lo >= 8 else lo + 1
        self.setreg(dname, self.shift(self.getreg(dname), count, 4, "sha" if hi & 2 else "shl"))


def run(image, base=0x400, max_steps=5_000_000):
    cpu = M16C()
    cpu.mem[base:base + len(image)] = image
    cpu.pc = base
    for _ in range(max_steps):
        cpu.step()
        if cpu.halted:
            return cpu
    raise SimError("program never reached its halt loop")


def main():
    args = sys.argv[1:]
    base = 0x400
    regs = False
    max_steps = 5_000_000
    path = None
    i = 0
    while i < len(args):
        if args[i] == "--base":
            base = int(args[i + 1], 0)
            i += 2
        elif args[i] == "--regs":
            regs = True
            i += 1
        elif args[i] == "--max-steps":
            max_steps = int(args[i + 1])
            i += 2
        else:
            path = args[i]
            i += 1
    image = open(path, "rb").read()
    try:
        cpu = run(image, base, max_steps)
    except SimError as e:
        sys.exit(str(e))
    if regs:
        print(" ".join(f"{k}={v:04x}" for k, v in cpu.r.items()) + f" sp={cpu.sp:04x} flg={cpu.flg:04x}")
    print(sext(cpu.r["r0"], 16))


if __name__ == "__main__":
    main()
