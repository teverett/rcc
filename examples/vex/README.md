# vex

A "hello world" for Vex, a 9-register, 32-bit register machine: prints `Hello, Vex!` via
`vex_puts()` (see `src/rt/vex/vex.h`), which writes it to standard output one byte at a time
through the machine's own console device (`DEO` to port `0x18`).

- `make` runs an object-then-link pipeline: `main.c` compiles on its own (`--target=vex
  --format=coff`), `src/rt/vex/vex.lib` is built (or reused) via that directory's own Makefile,
  then the two link together with `--link --platform=vex-raw` into `build/main.raw` - a flat
  image the real interpreter loads at `0x0100` (see `docs/SPEC.md` in the sibling vex project).
- `make test` builds the reference interpreter vendored at `tests/sim/vex/vex.c` and runs
  `build/main.raw` under it for real, checking it printed exactly `Hello, Vex!` to standard
  output.
