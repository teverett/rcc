"""Runs main.raw on tests/coleco_sim.py's ColecoVision model (a z80-python Z80 core with the
machine's memory map, TMS9928A VDP and controller/sound ports) and checks that "HELLO, WORLD!"
lands in the name table with the display enabled and the program never writing to ROM.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))

from coleco_sim import ColecoSim  # noqa: E402

sim = ColecoSim(sys.argv[1])
sim.run()
assert sim.rom_writes == 0, f"wrote to ROM {sim.rom_writes} times"
assert sim.regs[1] & 0x40, "display left blanked"
row = sim.text_row(10)
assert row == b" " * 9 + b"HELLO, WORLD!" + b" " * 10, row
print("PASS")
