"""Runs main.raw on tests/atari5200_sim.py (py65's 6502 core plus a model of the 5200 BIOS's
VBLANK handler and the GTIA/POKEY/ANTIC registers) and checks that it prints "HELLO, WORLD!"
on its text screen, that the BIOS's VBLANK handler has pointed ANTIC at that screen's display
list and kept the background color, and that POKEY channel 1 holds the expected tone.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))
from atari5200_sim import Atari5200Sim

sim = Atari5200Sim(sys.argv[1])
sim.run()
for _ in range(2):
    sim.vblank()

expected = bytes(ord(c) - 32 for c in "HELLO, WORLD!")
row = sim.screen_row(0)
assert row[:len(expected)] == expected, f"screen row 0 is {row!r}"
dl = (sim.antic.get(0xD402), sim.antic.get(0xD403))
assert dl == (0xC0, 0x3F), f"expected ANTIC's display list at $3FC0, got {dl}"
assert sim.color(8) == 0x3A, f"expected COLBK to be $3A, got ${sim.color(8):02X}"
audf1, audc1 = sim.pokey.get(0xE800), sim.pokey.get(0xE801)
assert (audf1, audc1) == (60, 0xAF), f"expected AUDF1/AUDC1 60/$AF, got {audf1}/{audc1}"
print("PASS")
