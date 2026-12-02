"""Runs main.raw on tests/tms9900_sim.py's TI-99/4A model and checks that it prints
"HELLO, WORLD!" at row 10, column 9 in Graphics Mode I, with the font's "H" loaded into the
pattern table.

Usage: test.py MAINRAW
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))
from tms9900_sim import TMS9900Sim

with open(sys.argv[1], "rb") as f:
    sim = TMS9900Sim(f.read(), machine="ti994a")
ret = sim.run()
assert ret == 0, f"main returned {ret}"
vram = sim.vdp.vram
row = bytes(vram[0x1800 + 10 * 32:0x1800 + 11 * 32])
assert row == b" " * 9 + b"HELLO, WORLD!" + b" " * 10, f"row 10 is {row!r}"
assert sim.vdp.regs[1] == 0xC0 and sim.vdp.regs[2] == 6, f"VDP registers {sim.vdp.regs}"
assert any(vram[ord("H") * 8:ord("H") * 8 + 8]), "no pattern for 'H'"
print("PASS")
