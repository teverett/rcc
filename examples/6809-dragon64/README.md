# 6809-dragon64

A "hello world" for the Dragon 64 (Dragon Data Ltd), compiled and linked
against `src/rt/dragon64/` (see `dragon64.h`): clears the 32x16 text
screen to normal-video spaces and prints `HELLO, WORLD!` centered on
row 7, by storing VDG character codes straight into video RAM
(`$0400`-`$05FF`).

The Dragon 64 is a Dragon 32 with 64K of RAM, a second BASIC ROM
(selected by PIA1 port B bit 2) and a 6551 ACIA serial port at
`$FF04`-`$FF07`. It shares its CPU (6809E), SAM and 6847 VDG with the
Dragon 32 and the TRS-80 Color Computer, at the same addresses, so this
example uses the plain `6809` target and its `6809-raw`/`6809-decb`
platforms, as `examples/6809-dragon32` does. The runtime adds the serial
port to the Dragon 32's, calls BASIC's cassette routines through the
jump table of whichever mode (32K or 64K) BASIC is running in, and never
changes the ROM select bit.

`make` compiles `main.c` and `api_test.c` against `--platform=6809-raw`,
builds `src/rt/dragon64/`'s six library objects, and links:

- `build/main.raw`: `main.c` with `dragon64.lib`, a flat binary loaded at
  `$3000`.
- `build/main.decb`: the same program in the Disk Extended Color BASIC
  binary layout (`../../src/fileformat/decb/DecbFormat.h`), which XRoar
  loads directly. rcc doesn't produce a Dragon cassette image or a
  DragonDOS binary file.
- `build/api_test.raw`: `api_test.c`, which calls every `dragon64.h`
  function, with all six library objects, so every symbol must resolve.

`make test` runs `build/main.raw` on `tests/dragon64_sim.py` (the
project's MC6809 core plus a model of the Dragon 64's PIAs, SAM, ROM
select line, ACIA, printer port and the state BASIC leaves after `EXEC`)
through `test.py`, and checks the screen contents.
`tests/run_dragon64_rt_tests.sh` tests the whole library the same way,
with BASIC in both 32K and 64K mode.
