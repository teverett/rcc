#!/usr/bin/env python3
# Interpreter for rcc's saturn target (the byte-oriented dialect src/codegen/saturn/
# SaturnAssembler.cpp encodes, listed in tests/isa/saturn.txt - not real HP Saturn nibble code).
# Loads a --format=raw image at kSaturnBaseAddress (0x1000), runs it from there until `halt`
# (opcode 0x00), and prints register a as a signed 32-bit number, or TIMEOUT if the step limit
# runs out. Stops with an error on an undefined opcode.
#
# Usage: python3 tests/saturn_sim.py image.bin
import sys

BASE = 0x1000
MEMSIZE = 0x10000
STEP_LIMIT = 2_000_000
NO_BASE = 0xFF

path = sys.argv[1]
with open(path, "rb") as f:
    data = f.read()
mem = bytearray(MEMSIZE)
mem[BASE:BASE + len(data)] = data  # the raw image's byte 0 is logical address BASE, not 0

regs = [0, 0, 0, 0, 0]  # a, c, b, d0, d1 (SaturnAssembler.cpp's regNumber())


def u32(v):
    return v & 0xFFFFFFFF


def s32(v):
    v &= 0xFFFFFFFF
    return v - 0x100000000 if v & 0x80000000 else v


def rd32(addr):
    addr &= 0xFFFFFFFF
    return int.from_bytes(mem[addr:addr + 4], "little")


def wr32(addr, v):
    addr &= 0xFFFFFFFF
    mem[addr:addr + 4] = u32(v).to_bytes(4, "little")


def rd16(addr):
    addr &= 0xFFFFFFFF
    return int.from_bytes(mem[addr:addr + 2], "little")


def wr16(addr, v):
    addr &= 0xFFFFFFFF
    mem[addr:addr + 2] = (v & 0xFFFF).to_bytes(2, "little")


pc = BASE
cmp_a = 0
cmp_b = 0
halted = False
for _ in range(STEP_LIMIT):
    op = mem[pc]
    pc += 1

    def fetch8():
        global pc
        v = mem[pc]
        pc += 1
        return v

    def fetch32():
        global pc
        v = rd32(pc)
        pc += 4
        return v

    def read_src():
        tag = fetch8()
        return regs[fetch8()] if tag == 0 else fetch32()

    def mem_addr():
        base = fetch8()
        disp = fetch32()
        return u32(disp if base == NO_BASE else regs[base] + disp)

    if op == 0x00:  # halt
        halted = True
        break
    elif op == 0x01:  # clr
        regs[fetch8()] = 0
    elif op == 0x02:  # mov
        rd = fetch8()
        regs[rd] = u32(read_src())
    elif op == 0x03:  # ld
        rd = fetch8()
        regs[rd] = rd32(mem_addr())
    elif op == 0x04:  # st
        addr = mem_addr()
        wr32(addr, read_src())
    elif op == 0x05:  # add
        rd = fetch8()
        regs[rd] = u32(regs[rd] + read_src())
    elif op == 0x06:  # sub
        rd = fetch8()
        regs[rd] = u32(regs[rd] - read_src())
    elif op == 0x07:  # inc
        rd = fetch8()
        regs[rd] = u32(regs[rd] + 1)
    elif op == 0x08:  # dec
        rd = fetch8()
        regs[rd] = u32(regs[rd] - 1)
    elif op == 0x09:  # neg
        rd = fetch8()
        regs[rd] = u32(-regs[rd])
    elif op == 0x0A:  # and
        rd = fetch8()
        regs[rd] = u32(regs[rd] & read_src())
    elif op == 0x0B:  # or
        rd = fetch8()
        regs[rd] = u32(regs[rd] | read_src())
    elif op == 0x0C:  # xor
        rd = fetch8()
        regs[rd] = u32(regs[rd] ^ read_src())
    elif op == 0x0D:  # not
        rd = fetch8()
        regs[rd] = u32(~regs[rd])
    elif op == 0x0E:  # shl
        rd = fetch8()
        regs[rd] = u32(regs[rd] << (read_src() & 31))
    elif op == 0x0F:  # shr (logical)
        rd = fetch8()
        regs[rd] = u32(regs[rd]) >> (read_src() & 31)
    elif op == 0x10:  # sar (arithmetic)
        rd = fetch8()
        regs[rd] = u32(s32(regs[rd]) >> (read_src() & 31))
    elif op == 0x11:  # cmp
        rd = fetch8()
        cmp_a = regs[rd]
        cmp_b = read_src()
    elif op == 0x12:  # goto
        pc = fetch32()
    elif op == 0x13:  # gosbvl
        target = fetch32()
        regs[3] = u32(regs[3] - 4)
        wr32(regs[3], pc)
        pc = target
    elif op == 0x14:  # rtn
        pc = rd32(regs[3])
        regs[3] = u32(regs[3] + 4)
    elif 0x15 <= op <= 0x1E:  # jcc
        target = fetch32()
        cond = {
            0x15: cmp_a == cmp_b, 0x16: cmp_a != cmp_b,
            0x17: s32(cmp_a) < s32(cmp_b), 0x18: s32(cmp_a) <= s32(cmp_b),
            0x19: s32(cmp_a) > s32(cmp_b), 0x1A: s32(cmp_a) >= s32(cmp_b),
            0x1B: u32(cmp_a) < u32(cmp_b), 0x1C: u32(cmp_a) <= u32(cmp_b),
            0x1D: u32(cmp_a) > u32(cmp_b), 0x1E: u32(cmp_a) >= u32(cmp_b),
        }[op]
        if cond:
            pc = target
    elif op == 0x1F:  # push
        val = read_src()
        regs[3] = u32(regs[3] - 4)
        wr32(regs[3], val)
    elif op == 0x20:  # pop
        rd = fetch8()
        regs[rd] = rd32(regs[3])
        regs[3] = u32(regs[3] + 4)
    elif op == 0x21:  # jmpr
        rd = fetch8()
        pc = regs[rd]
    elif op == 0x22:  # gosbvlr
        rd = fetch8()
        target = regs[rd]
        regs[3] = u32(regs[3] - 4)
        wr32(regs[3], pc)
        pc = target
    elif op == 0x23:  # ldb
        rd = fetch8()
        regs[rd] = mem[mem_addr()]
    elif op == 0x24:  # stb
        addr = mem_addr()
        mem[addr] = read_src() & 0xFF
    elif op == 0x25:  # ldh
        rd = fetch8()
        regs[rd] = rd16(mem_addr())
    elif op == 0x26:  # sth
        addr = mem_addr()
        wr16(addr, read_src())
    else:
        raise RuntimeError(f"unsupported opcode {op:#x} at {pc - 1:#x}")
else:
    print("TIMEOUT")
    sys.exit(0)

if not halted:
    print("TIMEOUT")
    sys.exit(0)

print(s32(regs[0]))  # a
