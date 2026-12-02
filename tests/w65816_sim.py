"""A from-scratch WDC 65C816 simulator covering exactly the opcodes/addressing modes
W65816Codegen.cpp's own generated code (and W65816LinkerFactory.cpp's entry sequence) ever
emits - not the full 256-opcode instruction set (see tests/w65816_assembler_test.cpp for that;
no execution is needed to check an assembler's byte encoding). No SNES emulator runs headlessly
in this project's environment (checked: snes9x is a GUI-only macOS app; no pip-installable core
exists the way py65 covers the 6502/65C02 targets - see docs/known-bugs.md), so this project's
own established fallback for a target with no off-the-shelf simulator (see tests/m6809_cpu.py,
a from-scratch MC6809 core) is used here too, scoped down to just this backend's own subset:

  - addressing modes: absolute (3-byte instruction), direct-page-indirect-indexed-by-Y "(d),Y"
    (2-byte instruction, D register always 0), absolute-indirect "(a)" (jmp only), 16-bit
    immediate (3-byte instruction - this backend's assembler only ever emits 16-bit immediates;
    see W65816Assembler.h's own comment on why `i` means 16-bit here), relative (branches),
    implied.
  - instructions: lda/sta/adc/sbc/and/ora/eor (memory-addressed and 16-bit-immediate forms),
    asl/lsr/rol/ror/inc/dec/stz (memory only), ldx/ldy-immediate, jmp (plain and indirect), jsr,
    rts, pha, pla, clc/sec/sei/cli, every conditional branch plus bra, rep/sep, xce, tcs, mvn.

The accumulator/memory transfer width for lda/sta/adc/sbc/and/ora/eor/asl/lsr/rol/ror/inc/dec/stz
follows the P register's M flag (bit 5) at the time, exactly like real hardware - needed because
W65816Codegen.cpp's loadByteToAc()/storeAcByte() narrow it to 8 bits (`sep #0x20`) around a
single-byte access and then restore it (`rep #0x20`). Every *immediate* operand here is always
decoded as the fixed 2 bytes this backend's assembler always emits for it, regardless of M - see
W65816Codegen.h's own comment on why M is never 1 while an immediate instruction executes in
this backend's own generated code, the one case where this simplification would otherwise be
unsound on real hardware (whose M flag governs an immediate operand's own encoded length too,
not just a memory access's transfer width).

Usage: python3 -I tests/w65816_sim.py image.bin [base-address]
Prints the 16-bit signed value of A once the program reaches its halt loop (a JMP to itself),
or "TIMEOUT" if it never does.
"""
import sys

N_FLAG, V_FLAG, M_FLAG, X_FLAG, D_FLAG, I_FLAG, Z_FLAG, C_FLAG = 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01


class Trap(Exception):
    pass


class CPU:
    def __init__(self, mem, pc):
        self.mem = mem
        self.a = 0
        self.x = 0
        self.y = 0
        self.s = 0x01FF
        self.p = 0
        self.pc = pc

    def r8(self, addr):
        return self.mem[addr & 0xFFFF]

    def w8(self, addr, v):
        self.mem[addr & 0xFFFF] = v & 0xFF

    def r16(self, addr):
        return self.r8(addr) | (self.r8(addr + 1) << 8)

    def w16(self, addr, v):
        self.w8(addr, v & 0xFF)
        self.w8(addr + 1, (v >> 8) & 0xFF)

    def fetch8(self):
        v = self.r8(self.pc)
        self.pc = (self.pc + 1) & 0xFFFF
        return v

    def fetch16(self):
        lo = self.fetch8()
        hi = self.fetch8()
        return lo | (hi << 8)

    def mem_width(self):
        return 1 if (self.p & M_FLAG) else 2

    def read_mem_op(self, addr):
        return self.r8(addr) if self.mem_width() == 1 else self.r16(addr)

    def write_mem_op(self, addr, v):
        if self.mem_width() == 1:
            self.w8(addr, v)
        else:
            self.w16(addr, v)

    def mask(self, v):
        return v & (0xFF if self.mem_width() == 1 else 0xFFFF)

    def set_nz(self, v):
        v = self.mask(v)
        self.p &= ~(N_FLAG | Z_FLAG)
        sign_bit = 0x80 if self.mem_width() == 1 else 0x8000
        if v & sign_bit:
            self.p |= N_FLAG
        if v == 0:
            self.p |= Z_FLAG

    # Direct-page-indirect-indexed-by-Y: a 1-byte direct-page address (D register always 0, so
    # it's a plain memory address 0-255) holds a 16-bit pointer; the effective address is that
    # pointer plus Y.
    def addr_dp_ind_y(self):
        dp = self.fetch8()
        return (self.r16(dp) + self.y) & 0xFFFF

    def addr_abs(self):
        return self.fetch16()

    def push8(self, v):
        self.w8(self.s, v)
        self.s = (self.s - 1) & 0xFFFF

    def pop8(self):
        self.s = (self.s + 1) & 0xFFFF
        return self.r8(self.s)

    def push_mem_op(self, v):
        if self.mem_width() == 1:
            self.push8(v)
        else:
            self.push8((v >> 8) & 0xFF)
            self.push8(v & 0xFF)

    def pop_mem_op(self):
        if self.mem_width() == 1:
            return self.pop8()
        lo = self.pop8()
        hi = self.pop8()
        return lo | (hi << 8)

    # JSR/RTS always push/pop a full 16-bit address, regardless of M.
    def push16_fixed(self, v):
        self.push8((v >> 8) & 0xFF)
        self.push8(v & 0xFF)

    def pop16_fixed(self):
        lo = self.pop8()
        hi = self.pop8()
        return lo | (hi << 8)

    def adc(self, operand):
        carry_in = 1 if (self.p & C_FLAG) else 0
        a = self.mask(self.a)
        op = self.mask(operand)
        bits = 8 if self.mem_width() == 1 else 16
        signmask = 1 << (bits - 1)
        full = 1 << bits
        result = a + op + carry_in
        self.p &= ~(N_FLAG | V_FLAG | Z_FLAG | C_FLAG)
        if result >= full:
            self.p |= C_FLAG
        res = result & (full - 1)
        a_sign = a & signmask
        op_sign = op & signmask
        r_sign = res & signmask
        if (a_sign == op_sign) and (r_sign != a_sign):
            self.p |= V_FLAG
        if r_sign:
            self.p |= N_FLAG
        if res == 0:
            self.p |= Z_FLAG
        self.a = res

    def sbc(self, operand):
        self.adc((~self.mask(operand)) & (0xFF if self.mem_width() == 1 else 0xFFFF))

    def branch_if(self, cond):
        disp = self.fetch8()
        if disp >= 0x80:
            disp -= 0x100
        if cond:
            self.pc = (self.pc + disp) & 0xFFFF

    def step(self):
        op = self.fetch8()
        if op == 0x18:  # CLC
            self.p &= ~C_FLAG
        elif op == 0x38:  # SEC
            self.p |= C_FLAG
        elif op == 0x78:  # SEI
            self.p |= I_FLAG
        elif op == 0x58:  # CLI
            self.p &= ~I_FLAG
        elif op == 0xFB:  # XCE - this simulator never models emulation mode itself, only P's
            pass          # other flags, so XCE is a no-op here (the entry sequence runs it once).
        elif op == 0xEB:  # XBA - only reachable from this backend's own generated code through
            self.a = ((self.a & 0xFF) << 8) | ((self.a >> 8) & 0xFF)  # an `asm { }` block (see
            new_low = self.a & 0xFF                                  # tests/w65816/asm_block.c).
            self.p &= ~(N_FLAG | Z_FLAG)
            if new_low & 0x80:
                self.p |= N_FLAG
            if new_low == 0:
                self.p |= Z_FLAG
        elif op == 0x1B:  # TCS
            self.s = self.a & 0xFFFF
        elif op == 0xC2:  # REP
            self.p &= ~self.fetch8()
        elif op == 0xE2:  # SEP
            self.p |= self.fetch8()
        elif op == 0x48:  # PHA
            self.push_mem_op(self.a)
        elif op == 0x68:  # PLA
            self.a = self.pop_mem_op()
            self.set_nz(self.a)
        elif op == 0x60:  # RTS
            self.pc = (self.pop16_fixed() + 1) & 0xFFFF
        elif op == 0x20:  # JSR abs
            target = self.addr_abs()
            self.push16_fixed((self.pc - 1) & 0xFFFF)
            self.pc = target
        elif op == 0x4C:  # JMP abs
            self.pc = self.addr_abs()
        elif op == 0x6C:  # JMP (abs)
            ptr = self.addr_abs()
            self.pc = self.r16(ptr)
        elif op == 0x80:  # BRA
            self.branch_if(True)
        elif op == 0xF0:  # BEQ
            self.branch_if(self.p & Z_FLAG)
        elif op == 0xD0:  # BNE
            self.branch_if(not (self.p & Z_FLAG))
        elif op == 0x90:  # BCC
            self.branch_if(not (self.p & C_FLAG))
        elif op == 0xB0:  # BCS
            self.branch_if(self.p & C_FLAG)
        elif op == 0x10:  # BPL
            self.branch_if(not (self.p & N_FLAG))
        elif op == 0x30:  # BMI
            self.branch_if(self.p & N_FLAG)
        elif op == 0x50:  # BVC
            self.branch_if(not (self.p & V_FLAG))
        elif op == 0xA9:  # LDA # (always a fixed 2-byte immediate here - see this file's own
            self.a = self.fetch16()  # header comment)
            self.set_nz(self.a)
        elif op == 0xA2:  # LDX #
            self.x = self.fetch16()
        elif op == 0xA0:  # LDY #
            self.y = self.fetch16()
        elif op == 0x69:  # ADC #
            self.adc(self.fetch16())
        elif op == 0x29:  # AND #
            self.a = self.mask(self.a & self.fetch16())
            self.set_nz(self.a)
        elif op == 0x09:  # ORA #
            self.a = self.mask(self.a | self.fetch16())
            self.set_nz(self.a)
        elif op == 0x49:  # EOR #
            self.a = self.mask(self.a ^ self.fetch16())
            self.set_nz(self.a)
        elif op == 0xAD:  # LDA abs
            self.a = self.read_mem_op(self.addr_abs())
            self.set_nz(self.a)
        elif op == 0x8D:  # STA abs
            self.write_mem_op(self.addr_abs(), self.a)
        elif op == 0xB1:  # LDA (d),y
            self.a = self.read_mem_op(self.addr_dp_ind_y())
            self.set_nz(self.a)
        elif op == 0x91:  # STA (d),y
            self.write_mem_op(self.addr_dp_ind_y(), self.a)
        elif op == 0x6D:  # ADC abs
            self.adc(self.read_mem_op(self.addr_abs()))
        elif op == 0xED:  # SBC abs
            self.sbc(self.read_mem_op(self.addr_abs()))
        elif op == 0x2D:  # AND abs
            self.a = self.mask(self.a & self.read_mem_op(self.addr_abs()))
            self.set_nz(self.a)
        elif op == 0x0D:  # ORA abs
            self.a = self.mask(self.a | self.read_mem_op(self.addr_abs()))
            self.set_nz(self.a)
        elif op == 0x4D:  # EOR abs
            self.a = self.mask(self.a ^ self.read_mem_op(self.addr_abs()))
            self.set_nz(self.a)
        elif op == 0x9C:  # STZ abs
            self.write_mem_op(self.addr_abs(), 0)
        elif op in (0x0E, 0x4E, 0x2E, 0x6E, 0xEE, 0xCE):  # ASL/LSR/ROL/ROR/INC/DEC abs
            addr = self.addr_abs()
            v = self.read_mem_op(addr)
            bits = 8 if self.mem_width() == 1 else 16
            signmask = 1 << (bits - 1)
            fullmask = (1 << bits) - 1
            carry_in = 1 if (self.p & C_FLAG) else 0
            self.p &= ~C_FLAG
            if op == 0x0E:  # ASL
                if v & signmask:
                    self.p |= C_FLAG
                v = (v << 1) & fullmask
            elif op == 0x4E:  # LSR
                if v & 1:
                    self.p |= C_FLAG
                v = (v >> 1) & fullmask
            elif op == 0x2E:  # ROL
                if v & signmask:
                    self.p |= C_FLAG
                v = ((v << 1) | carry_in) & fullmask
            elif op == 0x6E:  # ROR
                if v & 1:
                    self.p |= C_FLAG
                v = ((v >> 1) | (carry_in << (bits - 1))) & fullmask
            elif op == 0xEE:  # INC
                v = (v + 1) & fullmask
            else:  # DEC
                v = (v - 1) & fullmask
            self.write_mem_op(addr, v)
            self.set_nz(v)
        elif op == 0x54:  # MVN destbank, srcbank
            destbank = self.fetch8()
            srcbank = self.fetch8()
            if destbank != 0 or srcbank != 0:
                raise Trap("w65816_sim.py only supports MVN within bank 0 (this backend's own "
                            "single-bank scope)")
            count = (self.a & 0xFFFF) + 1
            for _ in range(count):
                self.w8(self.y, self.r8(self.x))
                self.x = (self.x + 1) & 0xFFFF
                self.y = (self.y + 1) & 0xFFFF
            self.a = 0xFFFF
        else:
            raise Trap("w65816_sim.py doesn't implement opcode 0x%02X at PC 0x%04X "
                        "(this simulator only covers W65816Codegen.cpp's own generated "
                        "instruction subset - see this file's own header comment)" %
                        (op, (self.pc - 1) & 0xFFFF))


def run(data, base=0x8000, steps=4_000_000):
    mem = bytearray(0x10000)
    mem[base:base + len(data)] = data
    cpu = CPU(mem, base)
    for _ in range(steps):
        pc_before = cpu.pc
        cpu.step()
        if cpu.pc == pc_before:
            break
    else:
        return None
    val = cpu.a & 0xFFFF
    return val - 0x10000 if val >= 0x8000 else val


if __name__ == "__main__":
    with open(sys.argv[1], "rb") as f:
        image = f.read()
    base_addr = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0x8000
    result = run(image, base_addr)
    print("TIMEOUT" if result is None else result)
