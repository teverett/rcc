# 8080-h8

A "hello world" for the Heathkit H8, compiled and linked against
`src/rt/h8/` (see that directory's own `h8.h`/`h8.c`): writes
`HELLO, WORLD!\r\n` out through the H8-4 serial card's console UART
(data register `$E8`, line status register `$ED`) via the 8080's
`IN`/`OUT` instructions.

`make` runs the two-file pipeline: `main.c` compiles on its own
(`--platform=8080-raw`, which assumes `coff` since no `--link` is given yet
- see `docs/using.md`'s own `--platform` entry), `src/rt/h8/h8.lib`
is built (or reused) via that directory's own Makefile, then the two
combine via `--link --platform=8080-raw` into `build/main.raw` - a flat
binary loaded/entered at `$0100`, the same convention a real H8's front
panel would deposit a program at.

Since there's no H8 emulator in this project's own CI, CI instead runs
`build/main.raw` on a real, independent Z80 core (`z80-python`, object-code
compatible with the 8080 - see `src/codegen/i8080/I8080Assembler.h`'s own
header comment), with `test.py`'s own `read_port`/`write_port` callbacks
standing in for the console UART: every byte written to the data register
is captured and compared against the expected string.
