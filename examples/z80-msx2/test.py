"""Verifies main.raw (1) calls CHPUT ($00A2) once per character of "HELLO, WORLD!", in order,
with the character code in A each time, then (2) calls EXTROM ($015F) with IX pointing at SETPLT
($014D), and D/A/E set to msx2_set_palette(1, 7, 0, 0)'s documented register layout (D=palette
index, A=red<<4|blue, E=green) - run on a real Z80 core (z80-python).

There's no real MSX2 BIOS ROM dump bundled with this project (see src/rt/msx2/msx2.h's own
header comment), so both CHPUT and EXTROM are patched with a bare RET: this can't verify what a
real BIOS does with either call, only that msx_puts()/msx2_set_palette() set up the documented
calling convention and call the documented address, in the documented order - the same scope
tests/run_msx2_rt_tests.sh checks for each primitive individually. SETPLT itself is never
reached in this test (it lives in SUB-ROM, which EXTROM alone knows how to slot-switch into -
see this example's own README.md).

Usage: test.py MAINRAW
"""
import sys

from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()

CHPUT = 0x00A2
EXTROM = 0x015F
SETPLT = 0x014D

base = 0x4000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data
memory[CHPUT] = 0xC9  # RET
memory[EXTROM] = 0xC9  # RET

seen_chput = []
seen_extrom = []
cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=lambda p: 0xFF, write_port=lambda p, v: None)
cpu.pc = base + 10  # skip the 10-byte cartridge header (sig+init+statement+device+text)
cpu.sp = 0xF380
for _ in range(2_000_000):
    pc_before = cpu.pc
    if cpu.pc == CHPUT:
        seen_chput.append(cpu.a)
    if cpu.pc == EXTROM:
        seen_extrom.append((cpu.ix, cpu.a, cpu.d, cpu.e))
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jp halt"
        break
else:
    raise SystemExit("simulator never reached the halt loop (step limit exceeded)")

expected_chars = [ord(c) for c in "HELLO, WORLD!"]
assert seen_chput == expected_chars, (seen_chput, expected_chars)

# msx2_set_palette(1, 7, 0, 0): D=1 (index), A=(7<<4)|0=112 (red<<4|blue), E=0 (green); IX=SETPLT.
assert len(seen_extrom) == 1, seen_extrom
ix, a, d, e = seen_extrom[0]
assert ix == SETPLT, (ix, SETPLT)
assert (a, d, e) == (112, 1, 0), (a, d, e)

print("PASS")
