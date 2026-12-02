# w65816-snes

A minimal Super Nintendo/Super Famicom demo, compiled and linked against `src/rt/snes/` (see
that directory's own `snes.h`/`snes.c`): fills the whole 32x32 BG1 tilemap with one solid-color
tile, then lets the A button cycle the tile's color through eight values, read every frame via
the console's automatic joypad read.

There is no text on screen - the SNES has no built-in font, so a program supplies its own tile
graphics; drawing a readable font bitmap is out of scope for this minimal example, which instead
shows the three pieces every real SNES program needs together: VRAM/CGRAM setup
(`snes_vram_write_block()`/`snes_set_palette_color()`), vblank-synchronized timing
(`snes_wait_vblank()`), and joypad input (`snes_joypad_read()`).

`make` runs the three-file pipeline: `main.c` compiles on its own (`--platform=w65816-raw`,
object mode - see `docs/using.md`'s own `--platform` entry), `src/rt/snes/snes.lib` is built (or
reused) via that directory's own Makefile, then the two combine via `--link` into
`build/main.sfc` (the real LoROM cartridge image - see
`../../src/fileformat/snesrom/SnesRomFormat.h`) and `build/main.raw` (the same bytes without the
header/vector table, for a disassembler or future simulator).

`make test` cannot run `main.sfc` on real or emulated hardware: no SNES emulator in this
project's environment runs headlessly (checked: snes9x is a GUI-only macOS app with no
scriptable/CLI mode, and no `pip3`-installable SNES core exists the way `py65` covers the
6502/65C02 examples elsewhere in `examples/`). Instead it reimplements
`SnesRomFormatReader`'s own structural validation independently in Python (`test.py`): the image
is exactly 32768 bytes, its header fields match what this backend always writes, its checksum/
complement pair is internally consistent and matches the image's own contents, and its RESET
vector points at `$8000`. This confirms the build pipeline produces a well-formed cartridge; it
does not confirm the program behaves correctly once loaded - see `docs/known-bugs.md`.
