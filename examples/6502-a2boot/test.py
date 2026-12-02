"""Static checks on main.a2boot, the self-booting Apple ][ disk image this example links
(src/fileformat/apple2boot/Apple2BootDisk.h). There's no Disk II controller model anywhere in
this project (tests/apple2_sim.py explicitly doesn't implement $C0E0-$C0EF), so nothing here can
actually execute the boot sector's own nibble-reading code or confirm the disk boots - that needs
a real emulator (see this directory's README). This script only confirms the image has the shape
a real boot would need: the right size, a boot sector that starts the way Apple2BootSector.cpp
always starts, both GCR field prologues present, and the program's own "HELLO, WORLD!" bytes
sitting in track 0's data sectors where the boot sector would copy them from.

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

# Track 0, sector 0 is the boot sector; it always starts with SEI ($78) - see
# Apple2BootSector.cpp's own buildApple2BootSector().
assert image[0] == 0x78, f"boot sector should start with SEI (0x78), got {image[0]:#x}"

# Both GCR field prologues the boot sector searches for must appear somewhere in the sector it
# generated for itself.
boot_sector = image[0:SECTOR_SIZE]
assert boot_sector.find(bytes([0xD5, 0xAA, 0x96])) != -1, "address-field prologue D5 AA 96 missing from the boot sector"
assert boot_sector.find(bytes([0xD5, 0xAA, 0xAD])) != -1, "data-field prologue D5 AA AD missing from the boot sector"

# The linked program (main.c's own "HELLO, WORLD!" string) lives in track 0's data sectors,
# sector 1 onward - see Apple2BootDiskWriter::write().
program_region = image[SECTOR_SIZE:16 * SECTOR_SIZE]
assert b"HELLO, WORLD!" in program_region, "\"HELLO, WORLD!\" not found in track 0's data sectors"

print("PASS (static image checks only - see README.md to boot this for real in an emulator)")
