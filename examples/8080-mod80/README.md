# 8080-mod80

A "hello world" for the Intel Intellec 8/MOD 80, compiled and linked
against `src/rt/mod80/` (see that directory's own `mod80.h`/`mod80.c`):
writes `HELLO, WORLD!\r\n` out through the system's resident-monitor
console UART (data port `$00`, status port `$01`) via the 8080's
`IN`/`OUT` instructions.

`make` runs the two-file pipeline: `main.c` compiles on its own
(`--platform=8080-raw`, which assumes `coff` since no `--link` is given yet
- see `docs/using.md`'s own `--platform` entry), `src/rt/mod80/mod80.lib`
is built (or reused) via that directory's own Makefile, then the two
combine via `--link --platform=8080-hex` into `build/main.hex` - the
Intel HEX ASCII file a real MOD 80's monitor `R`(ead) command would load
off paper tape, the machine's own native tape format (see
`src/fileformat/hex/IntelHexFormat.h`).

Since there's no MOD 80 emulator in this project's own CI, CI instead runs
`build/main.hex` on a real, independent Z80 core (`z80-python`,
object-code compatible with the 8080 - see
`src/codegen/i8080/I8080Assembler.h`'s own header comment), with
`test.py`'s own small Intel HEX parser decoding the file into memory and
its own `read_port`/`write_port` callbacks standing in for the console
UART: every byte written to the data port is un-complemented and
compared against the expected string.
