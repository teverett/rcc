"""Runs main.gb on PyBoy (pip install pyboy - a real Game Boy emulator, not a stand-in) for a few
dozen frames and checks the result: the LCD is on with the background enabled, the five tiles
main.c set are in place with the solid pattern it loaded, the background palette and timer are
set the way main.c leaves them, the serial transfer it started finished (didn't hang), and the
program's own result (read back into HL, see SM83GameboyEntry.h) is 1.

Usage: test.py MAIN.gb
"""
import sys

try:
    from pyboy import PyBoy
except ImportError:
    print("pyboy not found - install it (e.g. 'pip install pyboy') to run this test")
    sys.exit(1)

rom = sys.argv[1]
pb = PyBoy(rom, window="null")
# The console's own boot ROM runs first (a little under 80 frames) before main.c's own code
# starts, which then itself waits 4 more VBlanks - this leaves generous room above both.
for _ in range(200):
    pb.tick()

lcdc = pb.memory[0xFF40]
assert lcdc == 0x81, "LCDC should be BG_ENABLE|ON (0x81), got %#x" % lcdc
assert pb.memory[0xFF47] == 0xE4, "BGP should be 0xE4"
assert pb.memory[0xFF07] & 0x07 == 0x07, "TAC's low 3 bits should be CLOCK_256|ENABLE (0x07) - the rest read back as 1s on real hardware"
assert pb.memory[0xFF02] & 0x80 == 0, "the serial transfer main.c started should have finished"

for x in range(5):
    tile = pb.memory[0x9800 + x]
    assert tile == 1, "tile map entry %d should be the solid tile (index 1), got %d" % (x, tile)
solid_tile = bytes(pb.memory[0x8000 + 16 + i] for i in range(16))
assert solid_tile == b"\xff" * 16, "tile pattern 1 should be the solid 0xff tile"

rf = pb.register_file
assert rf.HL == 1, "the program's own result should be 1, got %#x" % rf.HL

pb.stop()
print("PASS")
