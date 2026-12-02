"""A Motorola MC6809 CPU core for running rcc's --target=6809 output in tests.

Implements the documented MC6809 instruction set from the MC6809 data sheet's opcode map: every
page 0, page 2 ($10) and page 3 ($11) opcode, all indexed addressing modes (including indirect
forms), and the condition-code rules for each instruction. Undefined opcodes raise
IllegalOpcode. SYNC, CWAI, SWI/SWI2/SWI3 and RTI behave as documented; no interrupt line is
driven by this module itself - a caller raises one with irq()/firq()/nmi().

Memory is reached only through the `read(addr)` and `write(addr, value)` callables passed to
the constructor, so a machine model can map I/O registers however it needs.
"""

E, F, H, I, N, Z, V, C = 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01


class IllegalOpcode(Exception):
    pass


def _s8(v):
    return v - 0x100 if v & 0x80 else v


def _s16(v):
    return v - 0x10000 if v & 0x8000 else v


class CPU6809:
    def __init__(self, read, write):
        self.read = read
        self.write = write
        self.a = self.b = 0
        self.x = self.y = self.u = self.s = 0
        self.pc = 0
        self.dp = 0
        self.cc = I | F
        self.waiting = False
        self.icount = 0

    # --- registers -------------------------------------------------------------------------

    @property
    def d(self):
        return (self.a << 8) | self.b

    @d.setter
    def d(self, v):
        self.a = (v >> 8) & 0xFF
        self.b = v & 0xFF

    def _get_reg(self, code):
        return {0: lambda: self.d, 1: lambda: self.x, 2: lambda: self.y, 3: lambda: self.u,
                4: lambda: self.s, 5: lambda: self.pc, 8: lambda: self.a, 9: lambda: self.b,
                10: lambda: self.cc, 11: lambda: self.dp}[code]()

    def _set_reg(self, code, v):
        if code == 0:
            self.d = v & 0xFFFF
        elif code == 1:
            self.x = v & 0xFFFF
        elif code == 2:
            self.y = v & 0xFFFF
        elif code == 3:
            self.u = v & 0xFFFF
        elif code == 4:
            self.s = v & 0xFFFF
        elif code == 5:
            self.pc = v & 0xFFFF
        elif code == 8:
            self.a = v & 0xFF
        elif code == 9:
            self.b = v & 0xFF
        elif code == 10:
            self.cc = v & 0xFF
        elif code == 11:
            self.dp = v & 0xFF
        else:
            raise IllegalOpcode(f"bad TFR/EXG register code {code}")

    def _flag(self, mask, on):
        if on:
            self.cc |= mask
        else:
            self.cc &= ~mask & 0xFF

    def _nz8(self, v):
        self._flag(N, v & 0x80)
        self._flag(Z, (v & 0xFF) == 0)

    def _nz16(self, v):
        self._flag(N, v & 0x8000)
        self._flag(Z, (v & 0xFFFF) == 0)

    # --- memory helpers --------------------------------------------------------------------

    def rd8(self, addr):
        return self.read(addr & 0xFFFF) & 0xFF

    def wr8(self, addr, v):
        self.write(addr & 0xFFFF, v & 0xFF)

    def rd16(self, addr):
        return (self.rd8(addr) << 8) | self.rd8(addr + 1)

    def wr16(self, addr, v):
        self.wr8(addr, v >> 8)
        self.wr8(addr + 1, v)

    def fetch8(self):
        v = self.rd8(self.pc)
        self.pc = (self.pc + 1) & 0xFFFF
        return v

    def fetch16(self):
        v = self.rd16(self.pc)
        self.pc = (self.pc + 2) & 0xFFFF
        return v

    def push8(self, stack, v):
        sp = (getattr(self, stack) - 1) & 0xFFFF
        setattr(self, stack, sp)
        self.wr8(sp, v)

    def push16(self, stack, v):
        self.push8(stack, v & 0xFF)
        self.push8(stack, v >> 8)

    def pull8(self, stack):
        sp = getattr(self, stack)
        v = self.rd8(sp)
        setattr(self, stack, (sp + 1) & 0xFFFF)
        return v

    def pull16(self, stack):
        hi = self.pull8(stack)
        return (hi << 8) | self.pull8(stack)

    # --- addressing ------------------------------------------------------------------------

    _IDX_REG = ("x", "y", "u", "s")

    def ea_direct(self):
        return (self.dp << 8) | self.fetch8()

    def ea_extended(self):
        return self.fetch16()

    def ea_indexed(self):
        post = self.fetch8()
        reg = self._IDX_REG[(post >> 5) & 3]
        if not post & 0x80:
            off = post & 0x1F
            if off & 0x10:
                off -= 0x20
            return (getattr(self, reg) + off) & 0xFFFF
        mode = post & 0x0F
        indirect = post & 0x10
        r = getattr(self, reg)
        if mode == 0x0:
            if indirect:
                raise IllegalOpcode("indexed ,R+ has no indirect form")
            setattr(self, reg, (r + 1) & 0xFFFF)
            ea = r
        elif mode == 0x1:
            setattr(self, reg, (r + 2) & 0xFFFF)
            ea = r
        elif mode == 0x2:
            if indirect:
                raise IllegalOpcode("indexed ,-R has no indirect form")
            r = (r - 1) & 0xFFFF
            setattr(self, reg, r)
            ea = r
        elif mode == 0x3:
            r = (r - 2) & 0xFFFF
            setattr(self, reg, r)
            ea = r
        elif mode == 0x4:
            ea = r
        elif mode == 0x5:
            ea = r + _s8(self.b)
        elif mode == 0x6:
            ea = r + _s8(self.a)
        elif mode == 0x8:
            ea = r + _s8(self.fetch8())
        elif mode == 0x9:
            ea = r + self.fetch16()
        elif mode == 0xB:
            ea = r + self.d
        elif mode == 0xC:
            off = _s8(self.fetch8())
            ea = self.pc + off
        elif mode == 0xD:
            off = self.fetch16()
            ea = self.pc + off
        elif mode == 0xF:
            if not indirect:
                raise IllegalOpcode("indexed extended-indirect needs the indirect bit")
            ea = self.fetch16()
        else:
            raise IllegalOpcode(f"undefined indexed postbyte ${post:02X}")
        ea &= 0xFFFF
        if indirect:
            ea = self.rd16(ea)
        return ea

    def ea_for(self, mode):
        if mode == 1:
            return self.ea_direct()
        if mode == 2:
            return self.ea_indexed()
        return self.ea_extended()

    # --- ALU -------------------------------------------------------------------------------

    def add8(self, a, b, carry=0):
        r = a + b + carry
        self._flag(H, ((a & 0xF) + (b & 0xF) + carry) & 0x10)
        self._flag(C, r & 0x100)
        self._flag(V, (~(a ^ b) & (a ^ r)) & 0x80)
        r &= 0xFF
        self._nz8(r)
        return r

    def sub8(self, a, b, borrow=0):
        r = a - b - borrow
        self._flag(C, r < 0)
        self._flag(V, ((a ^ b) & (a ^ r)) & 0x80)
        r &= 0xFF
        self._nz8(r)
        return r

    def add16(self, a, b):
        r = a + b
        self._flag(C, r & 0x10000)
        self._flag(V, (~(a ^ b) & (a ^ r)) & 0x8000)
        r &= 0xFFFF
        self._nz16(r)
        return r

    def sub16(self, a, b):
        r = a - b
        self._flag(C, r < 0)
        self._flag(V, ((a ^ b) & (a ^ r)) & 0x8000)
        r &= 0xFFFF
        self._nz16(r)
        return r

    def logic8(self, r):
        self._nz8(r)
        self._flag(V, 0)
        return r & 0xFF

    def rmw(self, op, m):
        """Applies one of the read-modify-write group (opcode low nibble `op`) to byte `m`."""
        c = self.cc & C
        if op == 0x0:  # NEG
            r = (-m) & 0xFF
            self._flag(C, r != 0)
            self._flag(V, m == 0x80)
            self._nz8(r)
        elif op == 0x3:  # COM
            r = (~m) & 0xFF
            self._nz8(r)
            self._flag(V, 0)
            self._flag(C, 1)
        elif op == 0x4:  # LSR
            self._flag(C, m & 1)
            r = m >> 1
            self._nz8(r)
        elif op == 0x6:  # ROR
            self._flag(C, m & 1)
            r = (m >> 1) | (0x80 if c else 0)
            self._nz8(r)
        elif op == 0x7:  # ASR
            self._flag(C, m & 1)
            r = (m >> 1) | (m & 0x80)
            self._nz8(r)
        elif op == 0x8:  # ASL/LSL
            r = (m << 1) & 0xFF
            self._flag(C, m & 0x80)
            self._flag(V, (m ^ (m << 1)) & 0x80)
            self._nz8(r)
        elif op == 0x9:  # ROL
            r = ((m << 1) | (1 if c else 0)) & 0xFF
            self._flag(C, m & 0x80)
            self._flag(V, (m ^ (m << 1)) & 0x80)
            self._nz8(r)
        elif op == 0xA:  # DEC
            r = (m - 1) & 0xFF
            self._flag(V, m == 0x80)
            self._nz8(r)
        elif op == 0xC:  # INC
            r = (m + 1) & 0xFF
            self._flag(V, m == 0x7F)
            self._nz8(r)
        elif op == 0xD:  # TST
            self._nz8(m)
            self._flag(V, 0)
            return None
        elif op == 0xF:  # CLR
            self.cc = (self.cc & ~(N | V | C)) | Z
            r = 0
        else:
            raise IllegalOpcode(f"undefined read-modify-write op {op:X}")
        return r

    def cond(self, code):
        cc = self.cc
        n, z, v, c = bool(cc & N), bool(cc & Z), bool(cc & V), bool(cc & C)
        t = {
            0x0: True, 0x1: False, 0x2: not (c or z), 0x3: c or z, 0x4: not c, 0x5: c,
            0x6: not z, 0x7: z, 0x8: not v, 0x9: v, 0xA: not n, 0xB: n,
            0xC: n == v, 0xD: n != v, 0xE: (not z) and n == v, 0xF: z or n != v,
        }
        return t[code]

    # --- stack ops -------------------------------------------------------------------------

    def psh(self, stack, post):
        other = "u" if stack == "s" else "s"
        if post & 0x80:
            self.push16(stack, self.pc)
        if post & 0x40:
            self.push16(stack, getattr(self, other))
        if post & 0x20:
            self.push16(stack, self.y)
        if post & 0x10:
            self.push16(stack, self.x)
        if post & 0x08:
            self.push8(stack, self.dp)
        if post & 0x04:
            self.push8(stack, self.b)
        if post & 0x02:
            self.push8(stack, self.a)
        if post & 0x01:
            self.push8(stack, self.cc)

    def pul(self, stack, post):
        other = "u" if stack == "s" else "s"
        if post & 0x01:
            self.cc = self.pull8(stack)
        if post & 0x02:
            self.a = self.pull8(stack)
        if post & 0x04:
            self.b = self.pull8(stack)
        if post & 0x08:
            self.dp = self.pull8(stack)
        if post & 0x10:
            self.x = self.pull16(stack)
        if post & 0x20:
            self.y = self.pull16(stack)
        if post & 0x40:
            setattr(self, other, self.pull16(stack))
        if post & 0x80:
            self.pc = self.pull16(stack)

    def push_entire(self):
        self.cc |= E
        self.psh("s", 0xFF)

    # --- interrupts ------------------------------------------------------------------------

    def _vector(self, addr):
        self.pc = self.rd16(addr)
        self.waiting = False

    def nmi(self):
        self.push_entire()
        self.cc |= I | F
        self._vector(0xFFFC)

    def firq(self):
        if self.cc & F:
            return False
        self.cc &= ~E & 0xFF
        self.psh("s", 0x81)
        self.cc |= I | F
        self._vector(0xFFF6)
        return True

    def irq(self):
        if self.cc & I:
            return False
        self.push_entire()
        self.cc |= I
        self._vector(0xFFF8)
        return True

    # --- execution -------------------------------------------------------------------------

    def step(self):
        if self.waiting:
            return
        self.icount += 1
        op = self.fetch8()
        if op == 0x10:
            self._page2(self.fetch8())
        elif op == 0x11:
            self._page3(self.fetch8())
        else:
            self._page0(op)

    def _page0(self, op):
        hi, lo = op >> 4, op & 0x0F
        if hi in (0x0, 0x6, 0x7):
            ea = self.ea_direct() if hi == 0 else (self.ea_indexed() if hi == 6 else self.ea_extended())
            if lo == 0xE:
                self.pc = ea
                return
            r = self.rmw(lo, self.rd8(ea))
            if r is not None:
                self.wr8(ea, r)
            return
        if hi in (0x4, 0x5):
            reg = "a" if hi == 4 else "b"
            r = self.rmw(lo, getattr(self, reg))
            if r is not None:
                setattr(self, reg, r)
            return
        if hi == 0x1:
            self._misc1(op)
            return
        if hi == 0x2:
            off = _s8(self.fetch8())
            if self.cond(lo):
                self.pc = (self.pc + off) & 0xFFFF
            return
        if hi == 0x3:
            self._misc3(op)
            return
        self._alu(op)

    def _misc1(self, op):
        if op == 0x12:  # NOP
            return
        if op == 0x13:  # SYNC
            self.waiting = True
            return
        if op == 0x16:  # LBRA
            off = self.fetch16()
            self.pc = (self.pc + off) & 0xFFFF
            return
        if op == 0x17:  # LBSR
            off = self.fetch16()
            self.push16("s", self.pc)
            self.pc = (self.pc + off) & 0xFFFF
            return
        if op == 0x19:  # DAA
            a = self.a
            hi, lo = a >> 4, a & 0xF
            cf = 0
            if (self.cc & H) or lo > 9:
                cf |= 0x06
            if (self.cc & C) or hi > 9 or (hi > 8 and lo > 9):
                cf |= 0x60
            r = a + cf
            self._flag(C, (self.cc & C) or (r & 0x100))
            r &= 0xFF
            self.a = r
            self._nz8(r)
            return
        if op == 0x1A:  # ORCC
            self.cc |= self.fetch8()
            return
        if op == 0x1C:  # ANDCC
            self.cc &= self.fetch8()
            return
        if op == 0x1D:  # SEX
            self.a = 0xFF if self.b & 0x80 else 0
            self._nz16(self.d)
            self._flag(V, 0)
            return
        if op in (0x1E, 0x1F):  # EXG / TFR
            post = self.fetch8()
            src, dst = post >> 4, post & 0xF
            if (src & 8) != (dst & 8):
                raise IllegalOpcode(f"TFR/EXG between 8- and 16-bit registers (${post:02X})")
            if op == 0x1F:
                self._set_reg(dst, self._get_reg(src))
            else:
                vs, vd = self._get_reg(src), self._get_reg(dst)
                self._set_reg(dst, vs)
                self._set_reg(src, vd)
            return
        raise IllegalOpcode(f"undefined opcode ${op:02X}")

    def _misc3(self, op):
        if op <= 0x33:  # LEAX, LEAY, LEAS, LEAU
            ea = self.ea_indexed()
            reg = ("x", "y", "s", "u")[op & 3]
            setattr(self, reg, ea)
            if op <= 0x31:
                self._flag(Z, ea == 0)
            return
        if op == 0x34:
            self.psh("s", self.fetch8())
            return
        if op == 0x35:
            self.pul("s", self.fetch8())
            return
        if op == 0x36:
            self.psh("u", self.fetch8())
            return
        if op == 0x37:
            self.pul("u", self.fetch8())
            return
        if op == 0x39:  # RTS
            self.pc = self.pull16("s")
            return
        if op == 0x3A:  # ABX
            self.x = (self.x + self.b) & 0xFFFF
            return
        if op == 0x3B:  # RTI
            self.cc = self.pull8("s")
            if self.cc & E:
                self.pul("s", 0xFE)
            else:
                self.pc = self.pull16("s")
            return
        if op == 0x3C:  # CWAI
            self.cc &= self.fetch8()
            self.push_entire()
            self.waiting = True
            return
        if op == 0x3D:  # MUL
            r = self.a * self.b
            self.d = r
            self._flag(Z, r == 0)
            self._flag(C, r & 0x80)
            return
        if op == 0x3F:  # SWI
            self.push_entire()
            self.cc |= I | F
            self._vector(0xFFFA)
            return
        raise IllegalOpcode(f"undefined opcode ${op:02X}")

    def _alu(self, op):
        hi, lo = op >> 4, op & 0x0F
        mode = (hi - 8) & 3  # 0 immediate, 1 direct, 2 indexed, 3 extended
        is_b = hi >= 0xC
        reg = "b" if is_b else "a"

        def operand8():
            if mode == 0:
                return self.fetch8()
            return self.rd8(self.ea_for(mode))

        def operand16():
            if mode == 0:
                return self.fetch16()
            return self.rd16(self.ea_for(mode))

        def store_ea():
            if mode == 0:
                raise IllegalOpcode(f"undefined opcode ${op:02X} (store has no immediate form)")
            return self.ea_for(mode)

        r = getattr(self, reg)
        if lo == 0x0:
            setattr(self, reg, self.sub8(r, operand8()))
        elif lo == 0x1:
            self.sub8(r, operand8())
        elif lo == 0x2:
            setattr(self, reg, self.sub8(r, operand8(), self.cc & C))
        elif lo == 0x3:
            if is_b:
                self.d = self.add16(self.d, operand16())
            else:
                self.d = self.sub16(self.d, operand16())
        elif lo == 0x4:
            setattr(self, reg, self.logic8(r & operand8()))
        elif lo == 0x5:
            self.logic8(r & operand8())
        elif lo == 0x6:
            setattr(self, reg, self.logic8(operand8()))
        elif lo == 0x7:
            ea = store_ea()
            self.logic8(r)
            self.wr8(ea, r)
        elif lo == 0x8:
            setattr(self, reg, self.logic8(r ^ operand8()))
        elif lo == 0x9:
            setattr(self, reg, self.add8(r, operand8(), self.cc & C))
        elif lo == 0xA:
            setattr(self, reg, self.logic8(r | operand8()))
        elif lo == 0xB:
            setattr(self, reg, self.add8(r, operand8()))
        elif lo == 0xC:
            if is_b:
                self.d = self._ld16(operand16())
            else:
                self.sub16(self.x, operand16())
        elif lo == 0xD:
            if is_b:
                ea = store_ea()
                self._st16(ea, self.d)
            elif mode == 0:  # BSR
                off = _s8(self.fetch8())
                self.push16("s", self.pc)
                self.pc = (self.pc + off) & 0xFFFF
            else:  # JSR
                ea = self.ea_for(mode)
                self.push16("s", self.pc)
                self.pc = ea
        elif lo == 0xE:
            if is_b:
                self.u = self._ld16(operand16())
            else:
                self.x = self._ld16(operand16())
        else:
            ea = store_ea()
            self._st16(ea, self.u if is_b else self.x)

    def _ld16(self, v):
        self._nz16(v)
        self._flag(V, 0)
        return v

    def _st16(self, ea, v):
        self._nz16(v)
        self._flag(V, 0)
        self.wr16(ea, v)

    def _page2(self, op):
        hi, lo = op >> 4, op & 0x0F
        if hi == 0x2:
            off = self.fetch16()
            if self.cond(lo):
                self.pc = (self.pc + off) & 0xFFFF
            return
        if op == 0x3F:  # SWI2
            self.push_entire()
            self._vector(0xFFF4)
            return
        if hi >= 0x8 and lo in (0x3, 0xC, 0xE, 0xF):
            mode = (hi - 8) & 3
            low_half = hi < 0xC
            if lo == 0xF:
                if mode == 0:
                    raise IllegalOpcode(f"undefined opcode $10{op:02X}")
                ea = self.ea_for(mode)
                self._st16(ea, self.y if low_half else self.s)
                return
            v = self.fetch16() if mode == 0 else self.rd16(self.ea_for(mode))
            if low_half and lo == 0x3:
                self.sub16(self.d, v)
                return
            if low_half and lo == 0xC:
                self.sub16(self.y, v)
                return
            if lo == 0xE:
                if low_half:
                    self.y = self._ld16(v)
                else:
                    self.s = self._ld16(v)
                return
        raise IllegalOpcode(f"undefined opcode $10{op:02X}")

    def _page3(self, op):
        hi, lo = op >> 4, op & 0x0F
        if op == 0x3F:  # SWI3
            self.push_entire()
            self._vector(0xFFF2)
            return
        if 0x8 <= hi <= 0xB and lo in (0x3, 0xC):
            mode = hi - 8
            v = self.fetch16() if mode == 0 else self.rd16(self.ea_for(mode))
            self.sub16(self.u if lo == 0x3 else self.s, v)
            return
        raise IllegalOpcode(f"undefined opcode $11{op:02X}")
