"""Runs main.raw on tests/sms_sim.py's Master System model (a z80-python Z80 core with the
machine's memory map, VDP and sound ports) and checks the yellow block row lands in the name table
with its pattern and palette loaded, the 440 Hz tone is set up, and the program never writes to
ROM.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))

from sms_sim import SmsSim  # noqa: E402

sim = SmsSim(sys.argv[1])
ret = sim.run()
assert sim.rom_writes == 0, f"wrote to ROM {sim.rom_writes} times"
assert ret == 32, ret
assert sim.regs[1] & 0x40, "display left blanked"
assert sim.regs[0] == 0x24, hex(sim.regs[0])
assert [sim.name_entry(c, 12) for c in range(32)] == [1] * 32
assert sim.name_entry(0, 11) == 0 and sim.name_entry(0, 13) == 0
assert bytes(sim.vram[32:64]) == bytes([255, 0, 0, 0] * 8)
assert sim.cram[0] == 0x10 and sim.cram[1] == 0x0F, list(sim.cram[:2])
assert sim.tone[0] == 254 and sim.attenuation[0] == 4, (sim.tone, sim.attenuation)
print("PASS")
