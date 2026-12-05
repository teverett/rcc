# w65816-snes

A minimal Super Nintendo/Super Famicom demo, compiled and linked against `src/rt/snes/` (see
that directory's `snes.h`/`snes.c`): fills the whole 32x32 BG1 tilemap with one solid-color tile,
then lets the A button cycle the tile's color through eight values, read every frame via the
console's automatic joypad read.

There is no text on screen - the SNES has no built-in font, and drawing a readable font bitmap is
out of scope for this minimal example, which instead shows the three pieces every real SNES
program needs together: VRAM/CGRAM setup (`snes_vram_write_block()`/`snes_set_palette_color()`),
vblank-synchronized timing (`snes_wait_vblank()`), and joypad input (`snes_joypad_read()`).

- `make` compiles `main.c` on its own (`--platform=w65816-raw`, object mode - see
  `docs/using.md`'s `--platform` entry), builds (or reuses) `src/rt/snes/snes.lib`, then links
  into `build/main.sfc` (the real LoROM cartridge image - see
  `../../src/fileformat/snesrom/SnesRomFormat.h`) and `build/main.raw` (the same bytes without the
  header/vector table, for a disassembler or future simulator).
- No SNES emulator in this project's environment runs headlessly, so `make test` cannot run
  `main.sfc`. Instead `test.py` reimplements `SnesRomFormatReader`'s structural validation
  independently: the image is exactly 32768 bytes, its header fields match what this backend
  always writes, its checksum/complement pair is internally consistent, and its RESET vector
  points at `$8000`. This confirms the build pipeline produces a well-formed cartridge; it does
  not confirm the program behaves correctly once loaded.
