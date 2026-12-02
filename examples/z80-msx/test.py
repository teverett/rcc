"""Runs main.raw on tests/msx_sim.py's MSX model (a z80-python Z80 core with the MSX memory map
and the BIOS routines msx.c calls) and checks the program sets TEXT1 mode and its colors, prints
"HELLO, WORLD!" through CHPUT at the home position, keeps its global in RAM, and never writes to
ROM.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))

from msx_sim import MsxSim  # noqa: E402

sim = MsxSim(sys.argv[1])
ret = sim.run()
assert sim.rom_writes == 0, f"wrote to ROM {sim.rom_writes} times"
assert ret == 13, ret
assert sim.screen_mode == 0
assert sim.colors_applied == (0, 15, 1, 1), sim.colors_applied
assert sim.cursor == (1, 1), sim.cursor
assert bytes(sim.screen) == b"HELLO, WORLD!", bytes(sim.screen)
print("PASS")
