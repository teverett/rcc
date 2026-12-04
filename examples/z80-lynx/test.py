"""Verifies main.raw (linked at $6000 - the one bank code camplynx.cpp confirms is contiguous,
read/write RAM at the Camputers Lynx's own power-on-reset state) writes CRTC registers 14/15 to
0 and one byte (159) to the sound DAC's own port ($84), run on a real Z80 core (z80-python) - see
../z80-mtx/test.py's own header comment for the general shape; port numbers here come from
src/rt/lynx/lynx.h's own header comment instead.

Usage: test.py MAINRAW
"""
import sys

from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()

base = 0x6000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

crtc_selected = [None]
crtc_regs = {}
sound_writes = []


def read_port(port):
    port &= 0xFFFF
    # $86/$87 mirror across the whole upper address byte (see src/rt/lynx/lynx.h's own header
    # comment) - the same "A rides along on the upper byte" Z80 quirk every IN A,(n)/OUT (n),A
    # instruction has, so only the low byte is ever real here.
    if port & 0xFF == 0x86:
        return 0xFF
    if port & 0xFF == 0x87:
        return crtc_regs.get(crtc_selected[0], 0xFF)
    return 0xFF


def write_port(port, value):
    port &= 0xFFFF
    if port & 0xFF == 0x86:
        crtc_selected[0] = value
    elif port & 0xFF == 0x87:
        crtc_regs[crtc_selected[0]] = value
    elif port & 0xFF == 0x84:
        sound_writes.append(value)


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jp halt"
        break
else:
    raise SystemExit("simulator never reached the halt loop (step limit exceeded)")

assert crtc_regs.get(14) == 0, crtc_regs
assert crtc_regs.get(15) == 0, crtc_regs
assert sound_writes == [159], sound_writes
print("PASS")
