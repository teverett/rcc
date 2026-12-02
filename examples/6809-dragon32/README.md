# 6809-dragon32

A "hello world" for the Dragon 32 (Dragon Data Ltd), compiled and linked
against `src/rt/dragon32/` (see `dragon32.h`): clears the 32x16 text
screen to normal-video spaces and prints `HELLO, WORLD!` centered on
row 7, by storing VDG character codes straight into video RAM
(`$0400`-`$05FF`).

The Dragon 32 shares its CPU (6809E), SAM and 6847 VDG with the TRS-80
Color Computer, at the same addresses, so this example uses the plain
`6809` target and its `6809-raw`/`6809-decb` platforms, as
`examples/6809-coco` does. The runtime differs from the CoCo's where the
machines do: the keyboard matrix rows, the printer strobe on PIA1 port A
bit 1, and the printer and cassette support.

`make` compiles `main.c` and `api_test.c` against `--platform=6809-raw`,
builds `src/rt/dragon32/`'s five library objects, and links:

- `build/main.raw`: `main.c` with `dragon32.lib`, a flat binary loaded at
  `$3000`.
- `build/main.decb`: the same program in the Disk Extended Color BASIC
  binary layout (`../../src/fileformat/decb/DecbFormat.h`), which XRoar
  loads directly. rcc doesn't produce a Dragon cassette image or a
  DragonDOS binary file.
- `build/api_test.raw`: `api_test.c`, which calls every `dragon32.h`
  function, with all five library objects, so every symbol must resolve.

`make test` runs `build/main.raw` on `tests/dragon32_sim.py` (the
project's MC6809 core plus a model of the Dragon's PIAs, SAM, printer
port and the state BASIC leaves after `EXEC`) through `test.py`, and
checks the screen contents. `tests/run_dragon32_rt_tests.sh` tests the
whole library the same way.
