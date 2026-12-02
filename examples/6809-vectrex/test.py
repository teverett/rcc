"""Runs main.rom on tests/vectrex_sim.py (tests/m6809_cpu.py plus stand-ins for the Vectrex BIOS
routines src/rt/vectrex/ calls) for three frames, with button 1 of joystick 1 pressed from the
second frame, and checks the BIOS calls the program makes: the power-on tune started once, the
text, a 40-unit square drawn from (-20, -20), and the brightness raised while the button is down.

Usage: test.py MAINROM
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))
from vectrex_sim import VectrexSim

sim = VectrexSim(sys.argv[1])
sim.buttons = [0x00, 0x01, 0x01, 0x01]
sim.run(frames=4)

assert sim.of("music_start") == [(0xFD0D,)], sim.of("music_start")
assert sim.of("text") == [(-60, 60, b"HELLO VECTREX", -8, 0x48)] * 3, sim.of("text")
assert sim.of("intensity") == [(0x7F,), (0xFF,), (0xFF,)], sim.of("intensity")
square = [((-20, -20), (20, -20)), ((20, -20), (20, 20)), ((20, 20), (-20, 20)), ((-20, 20), (-20, -20))]
assert [l[:2] for l in sim.of("line")] == square * 3, sim.of("line")
assert sim.bios_ram_writes == 0
print("PASS")
