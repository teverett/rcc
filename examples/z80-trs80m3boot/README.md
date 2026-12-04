# z80-trs80m3boot

A "hello world" that boots itself directly on a real/emulated TRS-80 Model III - no TRSDOS, no
OS. `build/main.dsk` is a real 89,600-byte (35 tracks x 10 sectors x 256 bytes, single-sided,
single-density) bootable floppy image: track 0, sector 1 holds hand-written Z80 code
(`src/bootloader/trs80/Trs80BootSector.cpp`) that the ROM loads to `$4300` and runs
automatically on power-up (sector 0 is left unused - a Model III's own ROM boots from sector 1,
not sector 0, unlike a Model I's). That code reads the rest of the program off the disk directly
through the port-mapped WD1793 floppy disk controller and jumps straight into `main()` at
`$4400` (right after the boot sector's own 256 bytes - it's still running while it copies the
program in, so the program can't start any earlier) - see that file's own header comment for the
full design, and `docs/platforms.md`'s **trs80m3boot** entry.

`main.c` writes straight into video RAM (`$3C00`-`$3FFF`, the same hardware
`src/rt/trs80/trs80.c`'s own `trs80_puts()` writes to) rather than linking that library: the
library's whole object is bigger than the boot sector's 2,048-byte track-0-only budget (8
sectors - sector 1 is the boot sector itself and sector 0 is left unused - see
`src/fileformat/trs80boot/Trs80BootDisk.h`).

`make` runs the two-step pipeline: `main.c` compiles on its own (`--target=z80 --format=coff`),
then links via `--link --target=z80 --format=trs80m3boot --base=0x4400` into `build/main.dsk`.

## No verified emulator

There is no TRS-80 emulator anywhere in this project (the same gap `examples/z80-trs80`'s own
README notes for its `/CMD`-file example), so `make test` only checks `main.dsk`'s own byte
layout - the right size, the boot sector's first opcode, its three WD179x command bytes, and the
program's `"HELLO, WORLD!"` bytes sitting in track 0's data sectors - not that it actually boots.
The floppy-controller protocol itself is reconstructed from two real DOS boot-sector
disassemblies, not from a datasheet or a running machine, and is flagged as unverified in
`docs/known-bugs.md`.

To try booting it for real: a Model III emulator with WD1793 floppy-controller emulation (for
example [sdltrs](https://sdltrs.sourceforge.net/) or
[trs80gp](http://www.trs-80.org/trs80gp/)), loading `build/main.dsk` as drive 0 and powering on
from a cold start.
