"""Runs main.raw on tests/zx81_sim.py, entered from a SLOW-mode BASIC USR call, and checks the
text it puts in the display file, that the display ran while zx81_show() was active, and the
keyboard half-row value main returns to BASIC.

Usage: test.py MAINRAW
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests"))
from zx81_sim import Zx81Sim  # noqa: E402

sim = Zx81Sim(sys.argv[1], slow=True, keys={(5, 1)}, frame_steps=200)
result = sim.run()
screen = sim.screen()
assert screen[10] == " " * 8 + "HELLO FROM RCC" + " " * 10, repr(screen[10])
assert sim.ram[0x407D + 1 + 12 * 33 + 8] == 63 + 128
assert any(frame[10].strip() == "HELLO FROM RCC" for frame in sim.frames), "display never showed the text"
assert result == 0xFD, f"expected zx81_key_row(5) == 0xFD, got {result:#x}"
assert sim.display_on, "BASIC's SLOW mode wasn't restored"
print("PASS")
