# cortex-m33-rp2350

A "hello world" for the RP2350 (as on a Raspberry Pi Pico 2), built against `--target=cortex-m33`
(see `docs/platforms.md`'s own `cortex-m33`/`cortex-m33-rp2350` entries) and
`src/rt/rp2350/` (that directory's own `rp2350.h`/`rp2350.c`): drives GPIO25 (the Pico 2's own
user LED) high through SIO, then initializes UART0 and prints `HELLO, WORLD!` over it.

`make` runs the three-file pipeline: `main.c` compiles on its own (`--platform=cortex-m33-raw`),
`src/rt/rp2350/rp2350.lib` is built (or reused) via that directory's own Makefile, then the two
combine via `--link --base=0x10000000` (RP2350's real flash XIP base) into both
`build/main.raw` (a flat binary) and `build/main.uf2` (the real UF2 image - see
`../../src/fileformat/uf2/Uf2Format.h`) that copying onto a Pico 2 held in BOOTSEL mode flashes
and runs directly.

## Why no real hardware/emulator to test against

No QEMU, Renode, or other emulator with verified RP2350 support exists at the time this was
written (see `docs/known-bugs.md`). `make test` here only checks that `build/main.raw` and
`build/main.uf2` exist, the same convention `../tms9900-ti994a/` uses for a target with no
simulator wired into this project at all.

## What this doesn't do

This runtime never configures RP2350's clock generator (XOSC/PLL) or power manager - see
`src/rt/rp2350/rp2350.c`'s own header comment - so UART0's baud rate is only as accurate as
the `clkHz` the caller passes actually is. On real hardware fresh out of reset that's the
unconfigured ring oscillator, whose frequency isn't tightly specified; `main.c` uses its typical
value (12MHz) as a reasonable default. It also targets the Arm Cortex-M33 core only, never the
Hazard3 RISC-V core RP2350 can alternatively boot into, and never uses the Security Extension
(TrustZone) - see `ArmMCodegen.h`'s own comment.
