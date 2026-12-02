# z80-h89

A "hello world" for the Heath/Zenith H89, compiled and linked against
`src/rt/h89/` (see that directory's own `h89.h`/`h89.c`): writes
`HELLO, WORLD!\r\n` out through the H89's onboard 8250-compatible console
UART (data port `$E8`, line status register `$ED` - the ports the H89's
own MTR-88/MTR-90 ROM monitor, HDOS and CP/M all use for the console) via
the Z80's `IN`/`OUT` instructions, then reads one byte back and echoes it.

`make` runs the two-file pipeline: `main.c` compiles on its own
(`--platform=z80-raw`, which assumes `coff` since no `--link` is given yet
- see `docs/using.md`'s own `--platform` entry), `src/rt/h89/h89.lib` is
built (or reused) via that directory's own Makefile, then the two combine
via `--link --platform=z80-raw --base='$100'` into `build/main.raw` - a
flat binary loaded/entered at `$0100`, CP/M's TPA and the same address
HDOS's own program loader deposits a user program at on a real H89.

Since there's no H89 emulator in this project's own CI, CI instead runs
`build/main.raw` on a real, independent Z80 core (`z80-python`), with
`test.py`'s own `read_port`/`write_port` callbacks standing in for the
UART: every byte written to the data port is captured and compared
against the expected string, and the echoed input byte checks the
receive path too.
