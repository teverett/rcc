# z80-sol20

A "hello world" for the Processor Technology Sol-20, compiled and linked
against `src/rt/sol20/` (see that directory's own `sol20.h`/`sol20.c`):
writes `HELLO, WORLD!\r\n` out through the on-motherboard SDI serial port
(status port `$F8`, data port `$F9`) via the Z80's `IN`/`OUT` instructions.

`make` runs the two-file pipeline: `main.c` compiles on its own
(`--platform=z80-raw`, which assumes `coff` since no `--link` is given yet
- see `docs/using.md`'s own `--platform` entry), `src/rt/sol20/sol20.lib`
is built (or reused) via that directory's own Makefile, then the two
combine via `--link --platform=z80-raw` into `build/main.raw` - a flat
binary loaded/entered at `$8000`, the same convention a real Sol-20's
SOLOS/CONSOL monitor "RUN"/"GO" command would start at.

Since there's no Sol-20 emulator in this project's own CI, CI instead runs
`build/main.raw` on a real, independent Z80 core (`z80-python`), with
`test.py`'s own `read_port`/`write_port` callbacks standing in for the SDI
serial port: every byte written to the data port is captured and compared
against the expected string.
