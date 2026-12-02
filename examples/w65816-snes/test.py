"""Checks that main.sfc is a well-formed 32KB LoROM image: the right size, a RESET vector that
points at $8000, and a checksum/complement pair that is both internally consistent (sums to
$FFFF) and matches the image's own contents - the same structural validation
SnesRomFormatReader.read() performs (src/fileformat/snesrom/SnesRomFormat.h), reimplemented here
independently so this test doesn't just trust the writer that produced the file.

No SNES emulator runs headlessly in this project's environment (no scriptable/CLI snes9x build,
no pip-installable core the way py65 covers the 6502/65C02 targets elsewhere in this repo - see
docs/known-bugs.md), so this cannot execute main.sfc and check its on-screen behaviour the way
examples/6502-c64/test.py's py65-based check does for its own target.

Usage: test.py MAIN_SFC
"""
import sys

with open(sys.argv[1], "rb") as f:
    data = f.read()

assert len(data) == 32768, f"expected a 32768-byte LoROM image, got {len(data)} bytes"

header_off = 0x7FC0
title = data[header_off:header_off + 21]
assert title == b"RCC SNES PROGRAM     ", f"unexpected title field: {title!r}"
assert data[header_off + 21] == 0x20, "map mode byte should be $20 (LoROM, slow ROM)"
assert data[header_off + 23] == 0x05, "ROM size byte should be 5 (log2(32KB))"

complement = data[0x7FDC] | (data[0x7FDD] << 8)
checksum = data[0x7FDE] | (data[0x7FDF] << 8)
assert (checksum ^ complement) == 0xFFFF, "checksum and complement must sum to $FFFF"

total = 0
for i, b in enumerate(data):
    if 0x7FDC <= i <= 0x7FDF:
        continue
    total += b
assert (total & 0xFFFF) == checksum, "stored checksum doesn't match the image's own contents"

reset_vector = data[0x7FFC] | (data[0x7FFD] << 8)
assert reset_vector == 0x8000, f"RESET vector should point at $8000, got ${reset_vector:04X}"

print("PASS")
