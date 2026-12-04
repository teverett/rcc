# msp430x-freestanding

Same `main.c` as 68000-freestanding/pdp7-freestanding, compiled and linked as a freestanding
(bare-metal) binary for the `msp430x` target instead, producing a flat `main.bin` with no OS
or C library.

`make` runs the two-step compile then link pipeline used for freestanding targets, both steps
as `--platform=msp430x-raw` - the compile step assumes `coff` automatically since no `--link`
is given yet (see `docs/using.md`'s own `--platform` entry).

No MSP430/MSP430X simulator or emulator is wired into this project (see
`docs/known-bugs.md`), so `make test` only checks that `build/main.bin` exists.
