# z80-trs80m1boot

A "hello world" that boots itself directly on a real/emulated TRS-80 Model I - no TRSDOS, no OS.
`build/main.dsk` is a real 89,600-byte (35 tracks x 10 sectors x 256 bytes, single-sided,
single-density) bootable floppy image: track 0, sector 0 holds hand-written Z80 code
(`src/bootloader/trs80/Trs80BootSector.cpp`) that the ROM loads to `$4200` and runs
automatically on power-up. That code reads the rest of the program off the disk directly through
the memory-mapped WD1771 floppy disk controller and jumps straight into `main()` at `$4300` - see
that file's own header comment for the full design, and `docs/platforms.md`'s **trs80m1boot**
entry.

`main.c` writes straight into video RAM (`$3C00`-`$3FFF`, the same hardware
`src/rt/trs80/trs80.c`'s own `trs80_puts()` writes to) rather than linking that library: the
library's whole object is bigger than the boot sector's 2,304-byte track-0-only budget (9
sectors, sector 0 being the boot sector itself - see `src/fileformat/trs80boot/Trs80BootDisk.h`).

`make` runs the two-step pipeline: `main.c` compiles on its own (`--target=z80 --format=coff`),
then links via `--link --target=z80 --format=trs80m1boot --base=0x4300` into `build/main.dsk`.
`--base=0x4300` is the ROM's own fixed load address for the program (right after the boot sector,
which the ROM itself always loads at `$4200`) - not a choice this Makefile makes.

## No verified emulator

There is no TRS-80 emulator anywhere in this project (the same gap `examples/z80-trs80`'s own
README notes for its `/CMD`-file example), so `make test` only checks `main.dsk`'s own byte
layout - the right size, the boot sector's first opcode, its three WD179x command bytes, and the
program's `"HELLO, WORLD!"` bytes sitting in track 0's data sectors - not that it actually boots.
The floppy-controller protocol itself is reconstructed from two real DOS boot-sector
disassemblies, not from a datasheet or a running machine, and is flagged as unverified in
`docs/known-bugs.md`.

To try booting it for real: a Model I emulator with WD1771 floppy-controller emulation (for
example [sdltrs](https://sdltrs.sourceforge.net/) or
[trs80gp](http://www.trs-80.org/trs80gp/)), loading `build/main.dsk` as drive 0 and powering on
from a cold start.
