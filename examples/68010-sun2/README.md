# 68010-sun2

A minimal freestanding program for the Sun-2 workstation (MC68010, Multibus), printing a
message through the PROM monitor's `sunromvec` console call table (`src/rt/sun2/sun2.h`) rather
than touching the serial chip directly - see that header's own comment for why.

`make` builds and links a flat `main.raw` via `--platform=68010-sun2-raw`. There's no verified
Sun-2 emulator available to this project yet (see `docs/known-bugs.md`), so `make test` only
confirms the compile-then-link pipeline succeeds and produces a non-empty image; running it on
real hardware would mean depositing it at `0x2000` (`kSun2BaseAddress` in
`src/codegen/m68k/M68kAssembler.h`) through the monitor's own `l`/`e` commands and starting it
with `g 2000`.
