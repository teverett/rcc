"""Static checks on main.a2boot, the self-booting Apple ][ disk image this example links
(src/fileformat/apple2boot/Apple2BootDisk.h). There's no Disk II controller model anywhere in
this project (tests/apple2_sim.py explicitly doesn't implement $C0E0-$C0EF), so nothing here can
actually execute the boot sector's own nibble-reading code or confirm the disk boots - that needs
a real emulator (see this directory's README). This script only confirms the image has the shape
a real boot would need: the right size, a boot sector whose sector-count prefix and SEI
instruction are laid out the way Apple2BootSector.cpp always lays them out, and the program's own
"HELLO, WORLD!" bytes sitting in track 0's data sectors where the boot sector would copy them
from. This is a flat, un-nibblized sector dump (Apple2BootDisk.h's own header comment) - a real
GCR encoder such as MAME's own a2_16sect_format inserts the on-disk address/data-field prologues
when it writes this image to nibblized media, so those prologue bytes never appear literally in
this file and this script doesn't look for them.

Usage: test.py MAIN_A2BOOT
"""
import sys

with open(sys.argv[1], "rb") as f:
    image = f.read()

TRACKS = 35
SECTORS_PER_TRACK = 16
SECTOR_SIZE = 256

assert len(image) == TRACKS * SECTORS_PER_TRACK * SECTOR_SIZE, \
    f"expected a {TRACKS * SECTORS_PER_TRACK * SECTOR_SIZE}-byte image, got {len(image)}"

# Track 0, sector 0 is the boot sector. Byte 0 isn't boot code at all - it's the Autostart ROM's
# own sector-count prefix (sectorCount + 1), consumed by the ROM before it ever jumps to $0801 -
# see Apple2BootSector.cpp's own header comment and buildApple2BootSector(). The real first
# instruction, SEI ($78), sits at byte 1.
assert 2 <= image[0] <= 16, f"boot sector's sector-count prefix byte should be in [2,16], got {image[0]:#x}"
assert image[1] == 0x78, f"boot sector's first instruction should be SEI (0x78), got {image[1]:#x}"

# The linked program (main.c's own "HELLO, WORLD!" string) lives in track 0's data sectors,
# sector 1 onward - see Apple2BootDiskWriter::write().
program_region = image[SECTOR_SIZE:16 * SECTOR_SIZE]
assert b"HELLO, WORLD!" in program_region, "\"HELLO, WORLD!\" not found in track 0's data sectors"

print("PASS (static image checks only - see README.md to boot this for real in an emulator)")
