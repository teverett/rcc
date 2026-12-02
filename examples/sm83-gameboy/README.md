# sm83-gameboy

A Game Boy cartridge, compiled and linked against `src/rt/gameboy/` (see that directory's
`gameboy.h`). It turns the LCD off, loads one solid 8x8 tile into tile data, writes it across the
top-left five tiles of the background map, sets the background palette, turns the LCD back on
with the background enabled, starts the timer, sends "HELLO GAMEBOY" over the serial (link cable)
port, waits a few frames, and returns.

`make` compiles `main.c` on its own (`--platform=sm83-gameboy-coff`, which assumes `coff` since no
`--link` is given yet - see `docs/using.md`'s `--platform` entry), builds (or reuses)
`src/rt/gameboy/`'s four `.lib` files with that directory's Makefile, then links everything into
`build/main.gb`, a real Game Boy cartridge ROM image (`--format=gbrom` - see
`../../src/fileformat/gameboyrom/GameboyRomFormat.h`) with the standard header, Nintendo logo and
both checksums filled in.

`make test` runs `test.py`, which executes the cartridge on [PyBoy](https://github.com/Baekalfen/PyBoy)
(`pip install pyboy`), a real Game Boy emulator, and checks the LCD/palette/timer registers, the
tile data and tile map main.c wrote, that the serial transfer finished, and the program's own
result.
