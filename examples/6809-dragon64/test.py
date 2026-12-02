"""Runs main.raw on tests/dragon64_sim.py (tests/m6809_cpu.py plus a model of the Dragon 64's PIAs,
SAM and the state BASIC's CLOADM/EXEC leaves) and checks that it clears the text screen to
normal-video spaces and prints "HELLO, WORLD!" centered on row 7.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))
from dragon64_sim import Dragon64Sim

sim = Dragon64Sim(sys.argv[1], irq_every=500)
for a in range(0x0400, 0x0600):
    sim.mem[a] = 0x00
sim.run()

text = "HELLO, WORLD!"
expected = bytes((ord(c) & 63) | 64 for c in text)
row = bytes(sim.screen_byte(7, c) for c in range(32))
assert row[9:9 + len(text)] == expected, f"screen row 7 is {row!r}"
others = [sim.mem[a] for a in range(0x0400, 0x0600) if not (0x0400 + 7 * 32 + 9 <= a < 0x0400 + 7 * 32 + 9 + len(text))]
assert all(b == 0x60 for b in others), "screen not cleared to normal-video spaces"
assert sim.rom_writes == 0
assert sim.rom_switches == 0
print("PASS")
