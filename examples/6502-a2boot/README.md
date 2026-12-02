# 6502-a2boot

A "hello world" that boots itself directly on a real/emulated Apple ][ - no DOS 3.3, no ProDOS,
no filesystem of any kind. Track 0, sector 0 of `build/main.a2boot` holds hand-written 6502 boot
code (`src/bootloader/apple2/Apple2BootSector.cpp`) that replays the Disk II controller's own
GCR nibble protocol to read the rest of the program off track 0 and jump to it - see
`src/fileformat/apple2boot/Apple2BootDisk.h`'s own header comment for the exact disk layout, and
`docs/known-bugs.md`'s entry on the one piece of that decode this repo can't verify (no Disk II
controller model exists anywhere in this project's test suite).

`main.c` doesn't link `src/rt/apple2/apple2.lib` at all - that whole object is bigger than the
boot sector's own 3,840-byte track-0-only budget (15 sectors x 256 bytes - see
`Apple2BootDisk.h`). Instead it calls the Monitor ROM's `COUT` ($FDED) and `CROUT` ($FD8E)
directly via `asm { jsr ... }`, the same two calls `apple2.c`'s own `a2_cout()`/`a2_crout()`
wrap - `COUT` is firmware baked into every real/emulated Apple ][ regardless of how (or whether)
a disk was ever booted, so it works with no runtime library and no OS loaded at all.

`make` runs the two-step pipeline: `main.c` compiles on its own
(`--platform=6502-a2boot`, which assumes `coff` since no `--link` is given yet), then
`--link --platform=6502-a2boot --base=$2000` produces `build/main.a2boot`, a full 35-track,
143,360-byte disk image. `--base=$2000` is also where the boot sector's own generated code jumps
once it's finished loading - it clears the Apple ]['s own text page 1 (`$0400`-`$07FF`), which
`COUT` writes through and the default `$0600` base sits inside of.

## Running it in an emulator

This repo's own test suite has no Disk II controller model (`tests/apple2_sim.py` only exists to
drive the ProDOS MLI model `6502-dos33`/`6502-prodos` need, and explicitly doesn't implement
`$C0E0-$C0EF`), so `make test` only checks the disk image's own bytes (size, boot-sector opcode,
both GCR prologues, the "HELLO, WORLD!" bytes in track 0's data sectors - see `test.py`) rather
than actually booting it. To see it boot for real:

1. `make` to produce `build/main.a2boot`.
2. Open it in any Apple ][ emulator that mounts a plain DOS-order `.dsk`/`.do` image directly,
   e.g. [AppleWin](https://github.com/AppleWin/AppleWin) (Windows/Wine), [Virtual
   II](https://virtualii.com/) or [OpenEmulator](https://www.openemulator.org/) (macOS), or
   MAME's `apple2`/`apple2p` driver. `main.a2boot`'s bytes are already in that DOS-order
   convention (file offset `track*4096 + sector*256`), so no renaming or conversion is needed -
   some emulators are picky about the `.dsk` extension, in which case just copy/symlink
   `main.a2boot` to `main.dsk` first.
3. Insert it as drive 1 in slot 6 (the emulator's default floppy slot) and power on, or press
   `Ctrl`+`Reset`/`Ctrl`+`Apple`+`Reset` while it's inserted to force a cold reboot.
4. The screen clears, and `HELLO, WORLD!` prints in inverse video near the top, then the machine
   halts (the linker's own `halt: jmp halt` loop).

If it doesn't boot (a blank screen, a `BOOT ERROR`/`PR#6`-style disk-not-bootable screen, or a
crash into unrelated code), that's consistent with the accepted, documented risk in
`docs/known-bugs.md`: the 342-nibble-to-256-byte GCR decode in `Apple2BootSector.cpp` is a
best-effort reconstruction of the classic DOS 3.3/ProDOS algorithm, never verified against real
Disk II timing or a reference disassembly - this example exists to make that verification
possible, not to claim it's already done.
