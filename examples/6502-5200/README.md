# 6502-5200

A "hello world" for the Atari 5200, compiled and linked against `src/rt/atari5200/` (see that
directory's `atari5200.h`).

`main.c` replaces the BIOS splash screen with the library's 40x24 text screen
(`atari5200_text()`), prints "HELLO, WORLD!", sets the border color
(`atari5200_setcolor(8, ...)`) and starts a tone on POKEY channel 1 (`atari5200_sound(0, ...)`).

`make` compiles `main.c` (`--target=5200`, `coff`), builds `src/rt/atari5200/atari5200.lib`
and `atari5200_text.lib` through that directory's Makefile, and links all three with
`--link --target=5200 --format=a5200 --base='$8000'` into `build/main.a5200`, a 16K cartridge
image (`$B000`/`$A000`/`$8000`/`$4000` select a 4K/8K/16K/32K cartridge, each ending at
`$BFFF`; see `../../src/fileformat/a5200/Atari5200RomFormat.h`). It loads in any 5200 emulator
that reads a bare cartridge image (e.g. Altirra in 5200 mode).

`make test` links the same program as `build/main.raw` (identical bytes without the cartridge
header) and runs it with `test.py` on `../../tests/atari5200_sim.py`, py65's 6502 core plus a
model of the BIOS's VBLANK handler and the GTIA/POKEY/ANTIC registers. It checks the text in
screen memory, that ANTIC's display list pointer reaches the library's display list, the
background color and the POKEY tone.
