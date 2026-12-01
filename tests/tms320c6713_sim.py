#!/usr/bin/env python3
"""Instruction-level TMS320C6713 (C67x) simulator for rcc's tests.

Usage: tms320c6713_sim.py IMAGE.bin [--base 0x20000]

Loads a --format=raw image at BASE, starts at BASE and runs until the program reaches the
`halt: B halt` loop rcc's entry stub ends with (a branch to itself followed by five NOPs), then
prints B0 as a signed 32-bit number. Exits non-zero with a message on anything it does not model.

Semantics follow SPRU733A (TMS320C67x/C67x+ DSP CPU and Instruction Set Reference Guide):
- one instruction per execute packet (rcc never sets the p bit; a set p bit is an error here);
- creg/z predication on B0, B1, B2, A1, A2, read when the instruction issues;
- results land after the instruction's delay slots (loads 4, 16x16 multiplies 1, MPYI 8,
  MPYID/MPYDP 9, ADDSP/SUBSP/MPYSP/INTSP/SPINT/SPTRUNC/DPSP/DPINT/DPTRUNC 3, INTDP 4,
  ADDDP/SUBDP 6, SPDP/ABSDP/RCPDP/RSQRDP/CMPxxDP 1, everything else 0);
- a branch takes effect after 5 delay slots; `B label` is relative to PCE1, the address of the
  fetch packet (32-byte block) holding the branch; NOP n spends n cycles but stops early when a
  branch completes;
- 40-bit longs live in odd:even pairs with the odd register's upper 24 bits zero-filled.
Floating point is modelled for normal numbers in round-to-nearest mode only; a denormal,
infinite or NaN operand or result, RCPSP/RCPDP/RSQRSP/RSQRDP (whose mantissa bits the manual
leaves unspecified), IDLE, circular addressing (AMR != 0) and interrupts are reported as
unsupported rather than guessed.
"""

import math
import struct
import sys

MASK32 = 0xFFFFFFFF
MASK40 = (1 << 40) - 1
STEP_LIMIT = 20_000_000


class Unsupported(Exception):
    pass


def s32(v):
    v &= MASK32
    return v - (1 << 32) if v & 0x80000000 else v


def s40(v):
    v &= MASK40
    return v - (1 << 40) if v & (1 << 39) else v


def sext(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def lo16s(x):
    return sext(x, 16)


def hi16s(x):
    return sext(x >> 16, 16)


def lo16u(x):
    return x & 0xFFFF


def hi16u(x):
    return (x >> 16) & 0xFFFF


def sat32(v):
    return max(-(1 << 31), min((1 << 31) - 1, v))


def sat40(v):
    return max(-(1 << 39), min((1 << 39) - 1, v))


def f32_from_bits(b):
    return struct.unpack("<f", struct.pack("<I", b & MASK32))[0]


def bits_from_f32(f):
    return struct.unpack("<I", struct.pack("<f", f))[0]


def f64_from_bits(b):
    return struct.unpack("<d", struct.pack("<Q", b & ((1 << 64) - 1)))[0]


def bits_from_f64(f):
    return struct.unpack("<Q", struct.pack("<d", f))[0]


def check_sp_bits(b, what):
    exp = (b >> 23) & 0xFF
    if exp == 0xFF or (exp == 0 and (b & 0x7FFFFF) != 0):
        raise Unsupported(f"{what}: single-precision special value 0x{b:08x} (denormal/inf/NaN) not modelled")


def check_dp_bits(b, what):
    exp = (b >> 52) & 0x7FF
    if exp == 0x7FF or (exp == 0 and (b & ((1 << 52) - 1)) != 0):
        raise Unsupported(f"{what}: double-precision special value 0x{b:016x} not modelled")


def sp_result(f, what):
    try:
        b = bits_from_f32(f)
    except OverflowError:
        raise Unsupported(f"{what}: single-precision overflow not modelled")
    check_sp_bits(b, what)
    return b


def dp_result(f, what):
    if math.isinf(f) or math.isnan(f):
        raise Unsupported(f"{what}: double-precision overflow not modelled")
    b = bits_from_f64(f)
    check_dp_bits(b, what)
    return b


def round_half_even(x):
    return int(round(x))


class Machine:
    def __init__(self, image, base):
        self.base = base
        self.mem = bytearray(0x00200000)
        self.mem[0:len(image)] = image
        self.regs = [[0] * 16, [0] * 16]  # [side][num]; side 0 = A, 1 = B
        self.ctrl = {}
        self.pc = base
        self.cycle = 0
        self.pending = []  # (cycle, side, num, value)
        self.branch = None  # (cycle, target)

    # --- memory ---------------------------------------------------------------------------
    def addr_check(self, addr, n):
        off = addr - self.base
        if off < 0 or off + n > len(self.mem):
            raise Unsupported(f"memory access at 0x{addr:08x} outside the simulated RAM")
        if addr % n != 0:
            raise Unsupported(f"misaligned {n}-byte access at 0x{addr:08x}")
        return off

    def rd(self, addr, n):
        off = self.addr_check(addr, n)
        return int.from_bytes(self.mem[off:off + n], "little")

    def wr(self, addr, v, n):
        off = self.addr_check(addr, n)
        self.mem[off:off + n] = (v & ((1 << (8 * n)) - 1)).to_bytes(n, "little")

    # --- registers ------------------------------------------------------------------------
    def r(self, side, num):
        if num > 15:
            raise Unsupported(f"register number {num} exists only on the C64x")
        return self.regs[side][num]

    def rlong(self, side, num):
        return ((self.regs[side][num + 1] & 0xFF) << 32) | self.regs[side][num]

    def rdouble(self, side, num):
        return (self.regs[side][num + 1] << 32) | self.regs[side][num]

    def schedule(self, delay, side, num, value):
        if num > 15:
            raise Unsupported(f"register number {num} exists only on the C64x")
        self.pending.append((self.cycle + delay + 1, side, num, value & MASK32))

    def schedule_long(self, delay, side, num, value):
        value &= MASK40
        self.schedule(delay, side, num, value & MASK32)
        self.schedule(delay, side, num + 1, value >> 32)

    def schedule_double(self, delay, side, num, value):
        self.schedule(delay, side, num, value & MASK32)
        self.schedule(delay, side, num + 1, (value >> 32) & MASK32)

    def tick(self):
        """Ends the current cycle: lands writes due next cycle, and a completed branch."""
        self.cycle += 1
        still = []
        for c, side, num, v in self.pending:
            if c <= self.cycle:
                self.regs[side][num] = v
            else:
                still.append((c, side, num, v))
        self.pending = still
        if self.branch is not None and self.branch[0] <= self.cycle:
            self.pc = self.branch[1]
            self.branch = None
            return True
        return False

    def predicate_true(self, word):
        creg = (word >> 29) & 7
        z = (word >> 28) & 1
        if creg == 0:
            if z:
                raise Unsupported(f"reserved condition field in 0x{word:08x}")
            return True
        regs = {1: (1, 0), 2: (1, 1), 3: (1, 2), 4: (0, 1), 5: (0, 2)}
        if creg not in regs:
            raise Unsupported(f"creg {creg} is not a C67x predicate register (0x{word:08x})")
        v = self.r(*regs[creg])
        return (v == 0) if z else (v != 0)

    def set_branch(self, target):
        if self.branch is not None:
            raise Unsupported("a branch issued inside another branch's delay slots")
        self.branch = (self.cycle + 6, target & MASK32)

    # --- execution ------------------------------------------------------------------------
    def run(self):
        for _ in range(STEP_LIMIT):
            this_pc = self.pc
            word = self.rd(this_pc, 4)
            if word & 1:
                raise Unsupported(f"p bit set at 0x{this_pc:08x}: parallel execute packets are not modelled")
            self.pc = this_pc + 4
            if (word & 0xFFFE1FFC) == 0 and (word >> 13) & 0xF != 0xF:
                n = ((word >> 13) & 0xF) + 1
                for _ in range(n):
                    if self.tick():
                        break
                continue
            if (word & 0x7C) == 0x10:
                # A taken branch to itself followed by five NOPs is the halt loop.
                disp = sext(word >> 7, 21)
                target = ((this_pc & ~31) + disp * 4) & MASK32
                if (target == this_pc and self.branch is None and self.predicate_true(word)
                        and all(self.rd(this_pc + 4 * i, 4) == 0 for i in range(1, 6))):
                    return s32(self.r(1, 0))
            if self.predicate_true(word):
                self.execute(word, this_pc)
            self.tick()
        raise Unsupported("step limit reached")

    def execute(self, w, pc):
        s = (w >> 1) & 1
        if (w & 0xC) == 0x4:
            return self.exec_ldst(w, s)
        if (w & 0xC) == 0xC:
            return self.exec_ldst_long(w, s)
        if (w & 0x1C) == 0x18:
            return self.exec_l(w, s)
        if (w & 0x7C) == 0x40:
            return self.exec_d(w, s)
        if (w & 0x7C) == 0x00:
            return self.exec_m(w, s)
        if (w & 0x3C) == 0x20:
            return self.exec_s(w, s)
        if (w & 0x3C) == 0x28:
            dst = (w >> 23) & 0x1F
            cst = (w >> 7) & 0xFFFF
            if (w >> 6) & 1:
                self.schedule(0, s, dst, (self.r(s, dst) & 0xFFFF) | (cst << 16))
            else:
                self.schedule(0, s, dst, sext(cst, 16))
            return
        if (w & 0x3C) == 0x08:
            return self.exec_field(w, s)
        if (w & 0x7C) == 0x10:
            disp = sext(w >> 7, 21)
            self.set_branch((pc & ~31) + disp * 4)
            return
        if (w & 0x7C) == 0x50:
            dst = (w >> 23) & 0x1F
            self.schedule(0, s, dst, self.r(s, dst) + sext(w >> 7, 16))
            return
        if (w & 0xFFFE1FFC) == 0 and ((w >> 13) & 0xF) == 0xF:
            raise Unsupported("IDLE is not modelled")
        raise Unsupported(f"undecodable word 0x{w:08x} at 0x{pc:08x}")

    def fields(self, w, s):
        dst = (w >> 23) & 0x1F
        src2 = (w >> 18) & 0x1F
        src1 = (w >> 13) & 0x1F
        x = (w >> 12) & 1
        return dst, src2, src1, x

    # .L unit, opfield bits 5-11.
    def exec_l(self, w, s):
        dst, src2, src1, x = self.fields(w, s)
        op = (w >> 5) & 0x7F
        xs = s ^ x
        r = self.r
        c5 = sext(src1, 5)

        def a1():
            return r(s, src1)

        def x2():
            return r(xs, src2)

        def x1():
            return r(xs, src1)

        def l2():
            return self.rlong(s, src2)

        def put(v):
            self.schedule(0, s, dst, v)

        def putl(v):
            self.schedule_long(0, s, dst, v)

        if op == 0x03: return put(a1() + x2())
        if op == 0x23: return putl(s32(a1()) + s32(x2()))
        if op == 0x21: return putl(s32(x1()) + s40(l2()))
        if op == 0x02: return put(c5 + x2())
        if op == 0x20: return putl(c5 + s40(l2()))
        if op == 0x2B: return putl(a1() + x2())
        if op == 0x29: return putl(x1() + l2())
        if op == 0x7B: return put(a1() & x2())
        if op == 0x7A: return put(c5 & x2())
        if op == 0x7F: return put(a1() | x2())
        if op == 0x7E: return put(c5 | x2())
        if op == 0x6F: return put(a1() ^ x2())
        if op == 0x6E: return put(c5 ^ x2())
        if op == 0x53: return put(int(s32(a1()) == s32(x2())))
        if op == 0x52: return put(int(c5 == s32(x2())))
        if op == 0x51: return put(int(s32(x1()) == s40(l2())))
        if op == 0x50: return put(int(c5 == s40(l2())))
        if op == 0x47: return put(int(s32(a1()) > s32(x2())))
        if op == 0x46: return put(int(c5 > s32(x2())))
        if op == 0x45: return put(int(s32(x1()) > s40(l2())))
        if op == 0x44: return put(int(c5 > s40(l2())))
        if op == 0x57: return put(int(s32(a1()) < s32(x2())))
        if op == 0x56: return put(int(c5 < s32(x2())))
        if op == 0x55: return put(int(s32(x1()) < s40(l2())))
        if op == 0x54: return put(int(c5 < s40(l2())))
        if op == 0x4F: return put(int(a1() > x2()))
        if op == 0x4E: return put(int(src1 > x2()))
        if op == 0x4D: return put(int(x1() > l2()))
        if op == 0x4C: return put(int(src1 > l2()))
        if op == 0x5F: return put(int(a1() < x2()))
        if op == 0x5E: return put(int(src1 < x2()))
        if op == 0x5D: return put(int(x1() < l2()))
        if op == 0x5C: return put(int(src1 < l2()))
        if op == 0x07: return put(a1() - x2())
        if op == 0x17: return put(x1() - r(s, src2))
        if op == 0x27: return putl(s32(a1()) - s32(x2()))
        if op == 0x37: return putl(s32(x1()) - s32(r(s, src2)))
        if op == 0x06: return put(c5 - s32(x2()))
        if op == 0x24: return putl(c5 - s40(l2()))
        if op == 0x2F: return putl(a1() - x2())
        if op == 0x3F: return putl(x1() - r(s, src2))
        if op == 0x13: return put(sat32(s32(a1()) + s32(x2())))
        if op == 0x31: return putl(sat40(s32(x1()) + s40(l2())))
        if op == 0x12: return put(sat32(c5 + s32(x2())))
        if op == 0x30: return putl(sat40(c5 + s40(l2())))
        if op == 0x0F: return put(sat32(s32(a1()) - s32(x2())))
        if op == 0x1F: return put(sat32(s32(x1()) - s32(r(s, src2))))
        if op == 0x0E: return put(sat32(c5 - s32(x2())))
        if op == 0x2C: return putl(sat40(c5 - s40(l2())))
        if op == 0x40: return put(sat32(s40(l2())))
        if op == 0x4B:
            a, b = a1(), x2()
            return put((((a - b) << 1) + 1) if a >= b else (a << 1))
        if op == 0x6B or op == 0x6A:
            bit = (a1() if op == 0x6B else src1) & 1
            v = x2()
            n = 0
            for i in range(31, -1, -1):
                if (v >> i) & 1 == bit:
                    break
                n += 1
            return put(n)
        if op == 0x63:
            v = s32(x2())
            n = 0
            sign = (v >> 31) & 1
            for i in range(30, -1, -1):
                if (v >> i) & 1 != sign:
                    break
                n += 1
            return put(n)
        if op == 0x60:
            v = s40(l2())
            n = 0
            sign = (v >> 39) & 1
            for i in range(38, -1, -1):
                if (v >> i) & 1 != sign:
                    break
                n += 1
            return put(n)
        if op == 0x1A:
            v = s32(x2())
            return put(0x7FFFFFFF if v == -(1 << 31) else abs(v))
        if op == 0x38:
            v = s40(l2())
            return putl(((1 << 39) - 1) if v == -(1 << 39) else abs(v))
        # Floating point (.L)
        if op in (0x10, 0x11, 0x15):
            a, b = (a1(), x2()) if op != 0x15 else (x1(), r(s, src2))
            check_sp_bits(a, "ADDSP/SUBSP")
            check_sp_bits(b, "ADDSP/SUBSP")
            fa, fb = f32_from_bits(a), f32_from_bits(b)
            res = fa + fb if op == 0x10 else fa - fb
            return self.schedule(3, s, dst, sp_result(res, "ADDSP/SUBSP"))
        if op in (0x18, 0x19, 0x1D):
            if op == 0x1D:
                a, b = self.rdouble(xs, src1), self.rdouble(s, src2)
            else:
                a, b = self.rdouble(s, src1), self.rdouble(xs, src2)
            check_dp_bits(a, "ADDDP/SUBDP")
            check_dp_bits(b, "ADDDP/SUBDP")
            fa, fb = f64_from_bits(a), f64_from_bits(b)
            res = fa + fb if op == 0x18 else fa - fb
            v = dp_result(res, "ADDDP/SUBDP")
            self.schedule(6, s, dst, v & MASK32)
            self.schedule(6, s, dst + 1, v >> 32)
            return
        if op in (0x08, 0x09, 0x01):
            v = (r(s, src2) << 32) | r(s, src1)
            check_dp_bits(v, "DPINT/DPSP/DPTRUNC")
            f = f64_from_bits(v)
            if op == 0x09:
                return self.schedule(3, s, dst, sp_result(f, "DPSP"))
            n = round_half_even(f) if op == 0x08 else int(f)
            return self.schedule(3, s, dst, sat32(n))
        if op in (0x39, 0x3B):
            v = s32(x2()) if op == 0x39 else x2()
            b = bits_from_f64(float(v))
            self.schedule(4, s, dst, b & MASK32)
            self.schedule(4, s, dst + 1, b >> 32)
            return
        if op in (0x4A, 0x49):
            v = s32(x2()) if op == 0x4A else x2()
            return self.schedule(3, s, dst, sp_result(float(v), "INTSP"))
        if op in (0x0A, 0x0B):
            b = x2()
            check_sp_bits(b, "SPINT/SPTRUNC")
            f = f32_from_bits(b)
            n = round_half_even(f) if op == 0x0A else int(f)
            return self.schedule(3, s, dst, sat32(n))
        raise Unsupported(f".L opfield 0x{op:02x} (word 0x{w:08x}) is not a C67x instruction")

    # .S unit, opfield bits 6-11.
    def exec_s(self, w, s):
        dst, src2, src1, x = self.fields(w, s)
        op = (w >> 6) & 0x3F
        xs = s ^ x
        r = self.r
        c5 = sext(src1, 5)

        def a1():
            return r(s, src1)

        def x2():
            return r(xs, src2)

        def put(v, delay=0):
            self.schedule(delay, s, dst, v)

        def putl(v):
            self.schedule_long(0, s, dst, v)

        if op == 0x0D:
            if s != 1:
                raise Unsupported("register branch on .S1")
            return self.set_branch(x2())
        if op == 0x03 and src2 in (6, 7):
            return self.set_branch(self.ctrl.get(src2, 0))
        if op == 0x0F:
            if src2 == 0x10:
                raise Unsupported("reading PCE1 is not modelled")
            return put(self.ctrl.get(src2, 0))
        if op == 0x0E:
            v = x2()
            if dst == 0 and v != 0:
                raise Unsupported("circular addressing (AMR != 0) is not modelled")
            self.ctrl[dst] = v
            return
        if op == 0x07: return put(a1() + x2())
        if op == 0x06: return put(c5 + x2())
        if op == 0x17: return put(a1() - x2())
        if op == 0x16: return put(c5 - s32(x2()))
        if op == 0x1F: return put(a1() & x2())
        if op == 0x1E: return put(c5 & x2())
        if op == 0x1B: return put(a1() | x2())
        if op == 0x1A: return put(c5 | x2())
        if op == 0x0B: return put(a1() ^ x2())
        if op == 0x0A: return put(c5 ^ x2())
        if op in (0x01, 0x11):
            a, b = a1(), x2()
            sign = 1 if op == 0x01 else -1
            lo = (lo16s(a) + sign * lo16s(b)) & 0xFFFF
            hi = (hi16s(a) + sign * hi16s(b)) & 0xFFFF
            return put((hi << 16) | lo)
        if op in (0x33, 0x32, 0x13, 0x12):
            n = (a1() & 0x3F) if op in (0x33, 0x13) else src1
            n = min(n, 40)
            if op in (0x33, 0x32):
                return put((x2() << n) & MASK32)
            return putl((x2() << n) & MASK40)
        if op in (0x31, 0x30):
            n = min((a1() & 0x3F) if op == 0x31 else src1, 40)
            return putl((self.rlong(s, src2) << n) & MASK40)
        if op in (0x37, 0x36):
            n = min((a1() & 0x3F) if op == 0x37 else src1, 40)
            return put(s32(x2()) >> min(n, 39))
        if op in (0x35, 0x34):
            n = min((a1() & 0x3F) if op == 0x35 else src1, 40)
            return putl(s40(self.rlong(s, src2)) >> min(n, 39))
        if op in (0x27, 0x26):
            n = min((a1() & 0x3F) if op == 0x27 else src1, 40)
            return put(x2() >> n)
        if op in (0x25, 0x24):
            n = min((a1() & 0x3F) if op == 0x25 else src1, 40)
            return putl(self.rlong(s, src2) >> n)
        if op in (0x23, 0x22):
            n = (a1() & 0x1F) if op == 0x23 else src1
            v = s32(x2())
            res = v << n
            if res > (1 << 31) - 1:
                return put(0x7FFFFFFF)
            if res < -(1 << 31):
                return put(0x80000000)
            return put(res)
        if op in (0x3F, 0x2F, 0x2B, 0x3B):
            ctl = a1()
            csta, cstb = (ctl >> 5) & 0x1F, ctl & 0x1F
            return put(self.field_op({0x3F: 3, 0x2F: 1, 0x2B: 0, 0x3B: 2}[op], x2(), csta, cstb))
        # Floating point (.S)
        if op == 0x3C:
            b = x2()
            check_sp_bits(b, "ABSSP")
            return put(b & 0x7FFFFFFF)
        if op == 0x2C:
            v = (r(s, src2) << 32) | r(s, src1)
            check_dp_bits(v, "ABSDP")
            v &= (1 << 63) - 1
            self.schedule(1, s, dst, v & MASK32)
            self.schedule(1, s, dst + 1, v >> 32)
            return
        if op in (0x38, 0x39, 0x3A):
            a, b = a1(), x2()
            check_sp_bits(a, "CMPxxSP")
            check_sp_bits(b, "CMPxxSP")
            fa, fb = f32_from_bits(a), f32_from_bits(b)
            return put(int({0x38: fa == fb, 0x39: fa > fb, 0x3A: fa < fb}[op]))
        if op in (0x28, 0x29, 0x2A):
            a, b = self.rdouble(s, src1), self.rdouble(xs, src2)
            check_dp_bits(a, "CMPxxDP")
            check_dp_bits(b, "CMPxxDP")
            fa, fb = f64_from_bits(a), f64_from_bits(b)
            return put(int({0x28: fa == fb, 0x29: fa > fb, 0x2A: fa < fb}[op]), 1)
        if op == 0x02:
            b = x2()
            check_sp_bits(b, "SPDP")
            v = bits_from_f64(f32_from_bits(b))
            self.schedule(1, s, dst, v & MASK32)
            self.schedule(1, s, dst + 1, v >> 32)
            return
        if op in (0x2D, 0x3D, 0x2E, 0x3E):
            raise Unsupported("RCPSP/RCPDP/RSQRSP/RSQRDP approximations are not modelled")
        raise Unsupported(f".S opfield 0x{op:02x} (word 0x{w:08x}) is not a C67x instruction")

    @staticmethod
    def field_op(kind, v, csta, cstb):
        if kind in (0, 1):  # EXTU, EXT: shift left csta, shift right cstb
            t = (v << csta) & MASK32
            return (t >> cstb) if kind == 0 else (s32(t) >> cstb)
        if cstb < csta:
            return v
        mask = ((1 << (cstb - csta + 1)) - 1) << csta
        return (v | mask) if kind == 2 else (v & ~mask)

    def exec_field(self, w, s):
        dst = (w >> 23) & 0x1F
        src2 = (w >> 18) & 0x1F
        csta = (w >> 13) & 0x1F
        cstb = (w >> 8) & 0x1F
        kind = (w >> 6) & 3
        self.schedule(0, s, dst, self.field_op(kind, self.r(s, src2), csta, cstb))

    # .M unit, opfield bits 7-11.
    def exec_m(self, w, s):
        dst, src2, src1, x = self.fields(w, s)
        op = (w >> 7) & 0x1F
        xs = s ^ x
        a = 0 if op in (0x18, 0x1E, 0x06, 0x0C) else self.r(s, src1)
        b = self.r(xs, src2)
        c5 = sext(src1, 5) & MASK32
        table = {
            0x19: lambda: lo16s(a) * lo16s(b),
            0x18: lambda: lo16s(c5) * lo16s(b),
            0x01: lambda: hi16s(a) * hi16s(b),
            0x09: lambda: hi16s(a) * lo16s(b),
            0x0F: lambda: hi16u(a) * lo16u(b),
            0x0B: lambda: hi16s(a) * lo16u(b),
            0x03: lambda: hi16s(a) * hi16u(b),
            0x07: lambda: hi16u(a) * hi16u(b),
            0x0D: lambda: hi16u(a) * lo16s(b),
            0x05: lambda: hi16u(a) * hi16s(b),
            0x11: lambda: lo16s(a) * hi16s(b),
            0x17: lambda: lo16u(a) * hi16u(b),
            0x13: lambda: lo16s(a) * hi16u(b),
            0x15: lambda: lo16u(a) * hi16s(b),
            0x1B: lambda: lo16s(a) * lo16u(b),
            0x1E: lambda: lo16s(c5) * lo16u(b),
            0x1F: lambda: lo16u(a) * lo16u(b),
            0x1D: lambda: lo16u(a) * lo16s(b),
        }
        if op in table:
            return self.schedule(1, s, dst, table[op]())
        smpy = {0x1A: (lo16s, lo16s), 0x02: (hi16s, hi16s), 0x0A: (hi16s, lo16s), 0x12: (lo16s, hi16s)}
        if op in smpy:
            fa, fb = smpy[op]
            v = (fa(a) * fb(b)) << 1
            return self.schedule(1, s, dst, 0x7FFFFFFF if v == 0x80000000 else v)
        if op in (0x04, 0x06):
            av = s32(a) if op == 0x04 else sext(src1, 5)
            return self.schedule(8, s, dst, av * s32(b))
        if op in (0x08, 0x0C):
            av = s32(a) if op == 0x08 else sext(src1, 5)
            v = (av * s32(b)) & ((1 << 64) - 1)
            self.schedule(9, s, dst, v & MASK32)
            self.schedule(9, s, dst + 1, v >> 32)
            return
        if op == 0x1C:
            check_sp_bits(a, "MPYSP")
            check_sp_bits(b, "MPYSP")
            return self.schedule(3, s, dst, sp_result(f32_from_bits(a) * f32_from_bits(b), "MPYSP"))
        if op == 0x0E:
            da, db = self.rdouble(s, src1), self.rdouble(xs, src2)
            check_dp_bits(da, "MPYDP")
            check_dp_bits(db, "MPYDP")
            v = dp_result(f64_from_bits(da) * f64_from_bits(db), "MPYDP")
            self.schedule(9, s, dst, v & MASK32)
            self.schedule(9, s, dst + 1, v >> 32)
            return
        raise Unsupported(f".M opfield 0x{op:02x} (word 0x{w:08x}) is not a C67x instruction")

    # .D unit arithmetic, opfield bits 7-12. Syntax is `op src2, src1, dst`.
    def exec_d(self, w, s):
        dst, src2, src1, _ = self.fields(w, s)
        op = (w >> 7) & 0x3F
        base = self.r(s, src2)
        imm = op in (0x12, 0x13, 0x32, 0x36, 0x3A, 0x3D, 0x33, 0x37, 0x3B)
        reg1 = 0 if imm else self.r(s, src1)
        shifts = {0x30: 0, 0x32: 0, 0x34: 1, 0x36: 1, 0x38: 2, 0x3A: 2, 0x3C: 3, 0x3D: 3,
                  0x31: 0, 0x33: 0, 0x35: 1, 0x37: 1, 0x39: 2, 0x3B: 2}
        if op in (0x10, 0x12):
            return self.schedule(0, s, dst, base + (reg1 if op == 0x10 else src1))
        if op in (0x11, 0x13):
            return self.schedule(0, s, dst, base - (reg1 if op == 0x11 else src1))
        if op in shifts:
            if self.ctrl.get(0, 0) != 0:
                raise Unsupported("circular addressing (AMR != 0) is not modelled")
            sh = shifts[op]
            off = (src1 if imm else reg1) << sh
            sub = op in (0x31, 0x33, 0x35, 0x37, 0x39, 0x3B)
            return self.schedule(0, s, dst, base - off if sub else base + off)
        raise Unsupported(f".D opfield 0x{op:02x} (word 0x{w:08x}) is not a C67x instruction")

    def exec_ldst(self, w, s):
        srcdst = (w >> 23) & 0x1F
        base_r = (w >> 18) & 0x1F
        off_f = (w >> 13) & 0x1F
        mode = (w >> 9) & 0xF
        rbit = (w >> 8) & 1
        y = (w >> 7) & 1
        op = (w >> 4) & 7
        if self.ctrl.get(0, 0) != 0:
            raise Unsupported("circular addressing (AMR != 0) is not modelled")
        sizes = {1: (1, False), 2: (1, True), 0: (2, False), 4: (2, True), 6: (4, True), 3: (1, None),
                 5: (2, None), 7: (4, None)}
        if rbit:
            if op != 6:
                raise Unsupported(f"r bit with load/store op {op}")
            size, signed = 8, None
        else:
            size, signed = sizes[op]
        shift = {1: 0, 2: 1, 4: 2, 8: 3}[size]
        base = self.r(y, base_r)
        if mode & 0x4:
            off = self.r(y, off_f) << shift
        else:
            off = off_f << shift
        kind = mode & 0xB
        if kind == 0x0:
            addr, new = base - off, None
        elif kind == 0x1:
            addr, new = base + off, None
        elif kind == 0x8:
            addr = new = base - off
        elif kind == 0x9:
            addr = new = base + off
        elif kind == 0xA:
            addr, new = base, base - off
        elif kind == 0xB:
            addr, new = base, base + off
        else:
            raise Unsupported(f"reserved addressing mode {mode}")
        addr &= MASK32
        if new is not None:
            self.schedule(0, y, base_r, new)
        self.mem_access(op, rbit, size, signed, addr, s, srcdst)

    def exec_ldst_long(self, w, s):
        dst = (w >> 23) & 0x1F
        cst = (w >> 8) & 0x7FFF
        y = (w >> 7) & 1
        op = (w >> 4) & 7
        sizes = {1: (1, False), 2: (1, True), 0: (2, False), 4: (2, True), 6: (4, True), 3: (1, None),
                 5: (2, None), 7: (4, None)}
        size, signed = sizes[op]
        shift = {1: 0, 2: 1, 4: 2}[size]
        base = self.r(1, 15 if y else 14)
        self.mem_access(op, 0, size, signed, (base + (cst << shift)) & MASK32, s, dst)

    def mem_access(self, op, rbit, size, signed, addr, s, reg):
        if rbit:
            lo = self.rd(addr, 4)
            hi = self.rd(addr + 4, 4)
            self.schedule(4, s, reg, lo)
            self.schedule(4, s, reg + 1, hi)
            return
        if signed is None:
            self.wr(addr, self.r(s, reg), size)
            return
        v = self.rd(addr, size)
        if signed:
            v = sext(v, 8 * size)
        self.schedule(4, s, reg, v)


def main():
    args = sys.argv[1:]
    base = 0x00020000
    if "--base" in args:
        i = args.index("--base")
        base = int(args[i + 1], 0)
        del args[i:i + 2]
    if len(args) != 1:
        print(__doc__.strip().splitlines()[2], file=sys.stderr)
        return 2
    with open(args[0], "rb") as f:
        image = f.read()
    m = Machine(image, base)
    try:
        result = m.run()
    except Unsupported as e:
        print(f"SIM ERROR: {e}")
        return 1
    print(result)
    return 0


if __name__ == "__main__":
    sys.exit(main())
