"""Runs main.raw on tests/gamegear_sim.py's Game Gear model (a z80-python Z80 core with the
machine's memory map, VDP and sound ports) and checks the yellow block row lands in the name table
with its pattern and palette loaded, the 440 Hz tone is set up, and the program never writes to
ROM.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))

from gamegear_sim import GameGearSim  # noqa: E402

sim = GameGearSim(sys.argv[1])
ret = sim.run()
assert sim.rom_writes == 0, f"wrote to ROM {sim.rom_writes} times"
assert ret == 20, ret
assert sim.regs[1] & 0x40, "display left blanked"
assert [sim.name_entry(c, 12) for c in range(6, 26)] == [1] * 20
assert sim.name_entry(5, 12) == 0 and sim.name_entry(26, 12) == 0
assert bytes(sim.vram[32:64]) == bytes([255, 0, 0, 0] * 8)
assert sim.cram[0] == 0x400 and sim.cram[1] == 0x0FF, sim.cram[:2]
assert sim.tone[0] == 254 and sim.attenuation[0] == 4, (sim.tone, sim.attenuation)
assert sim.stereo == 255
print("PASS")
