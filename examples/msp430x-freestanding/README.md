# msp430x-freestanding

Same `main.c` as the other `-freestanding` examples, compiled and linked as a freestanding
(bare-metal) binary for the `msp430x` target, producing a flat `main.bin` with no OS or C library.

- `make` runs the two-step compile-then-link pipeline, both steps as `--platform=msp430x-raw` (the
  compile step defaults to `coff` since `--link` isn't given yet - see `docs/using.md`'s
  `--platform` entry).
- No MSP430/MSP430X simulator is wired into this project (see `docs/known-bugs.md`), so
  `make test` only checks that `build/main.bin` exists.
