"""Static checks on main.dsk, the self-booting TRS-80 Model III disk image this example links
(src/fileformat/trs80boot/Trs80BootDisk.h). There's no TRS-80 emulator anywhere in this project,
so nothing here can actually execute the boot sector's own floppy-controller code or confirm the
disk boots - that needs a real emulator (see this directory's README). This script only confirms
the image has the shape a real boot would need: the right size, a boot sector that starts the
way Trs80BootSector.cpp always starts (at track 0, sector 1 - sector 0 is left unused on a
Model III disk), the three FDC command bytes it depends on, and the program's own
"HELLO, WORLD!" bytes sitting where the boot sector would read them from.

Usage: test.py MAIN_DSK
"""
import sys

with open(sys.argv[1], "rb") as f:
    image = f.read()

TRACKS = 35
SECTORS_PER_TRACK = 10
SECTOR_SIZE = 256

assert len(image) == TRACKS * SECTORS_PER_TRACK * SECTOR_SIZE, \
    f"expected a {TRACKS * SECTORS_PER_TRACK * SECTOR_SIZE}-byte image, got {len(image)}"

# Track 0, sector 0 is left unused on a Model III disk; the boot sector is sector 1 (disk offset
# 256) and always starts with DI ($F3) - see Trs80BootSector.cpp's own buildTrs80BootSector().
assert all(b == 0 for b in image[0:SECTOR_SIZE]), "track 0, sector 0 should be left zero-filled (unused)"
assert image[SECTOR_SIZE] == 0xF3, f"boot sector should start with DI (0xF3), got {image[SECTOR_SIZE]:#x}"

boot_sector = image[SECTOR_SIZE:2 * SECTOR_SIZE]
for command_byte, name in ((0x0B, "Restore"), (0x8C, "Read Sector"), (0xD0, "Force Interrupt")):
    assert command_byte in boot_sector, f"{name} (0x{command_byte:02X}) missing from the boot sector"

# The linked program (main.c's own "HELLO, WORLD!" string) lives in track 0, sector 2 onward -
# see Trs80BootDiskWriter::write().
program_region = image[2 * SECTOR_SIZE:SECTORS_PER_TRACK * SECTOR_SIZE]
assert b"HELLO, WORLD!" in program_region, "\"HELLO, WORLD!\" not found in track 0's data sectors"

print("PASS (static image checks only - see README.md to boot this for real in an emulator)")
