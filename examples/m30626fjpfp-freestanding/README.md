# m30626fjpfp-freestanding

Compiles and links `main.c` as a freestanding (bare-metal) binary for the `m30626fjpfp` target,
producing a flat `main.bin` with no OS or C library.

- `make` compiles and links in two steps, both as `--platform=m30626fjpfp-raw` (the compile step
  defaults to `coff` since `--link` isn't given yet - see `docs/using.md`'s `--platform` entry).
- `make test` runs `main.bin` on `tests/m16c_sim.py`, the project's M16C/60 simulator, and checks
  that `main` returns 45 (the sum 0+1+...+9).
