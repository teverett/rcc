"""Runs main.raw on tests/cpc_sim.py's Amstrad CPC model (a z80-python core with the CPC's
upper-byte I/O decoding, Gate Array and ROM overlays) and checks the mode, pens, border and the
plotted X shape.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))

from cpc_sim import CpcSim  # noqa: E402

sim = CpcSim(sys.argv[1], firmware_interrupts=True)
sim.run()

assert not sim.stray_io, f"I/O reached the wrong device: {sim.stray_io[:8]!r}"
assert sim.mode == 2, f"expected mode 2, got {sim.mode}"
assert sim.rom_config & 0x0C == 0x0C, "both ROMs should be paged out"
assert sim.pens[0] == 0 and sim.pens[1] == 26 and sim.pens[16] == 1, sim.pens

for x in range(32):
    for y in (76 - x, 76 + x):
        assert sim.pixel(100 + x, y, 2), f"expected pixel ({100 + x},{y}) set"
lit = sum(bin(b).count("1") for b in sim.ram[0xC000:0xFE00])
assert lit == 63, f"expected 63 lit pixels (x=0 plots (100,76) twice), got {lit}"

print("PASS")
