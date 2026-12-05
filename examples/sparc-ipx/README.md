# sparc-ipx

Compiles and links `main.c` for rcc's `sparc` target (bare-metal SPARC V8) against
`src/rt/ipx/ipx.lib`, a runtime library named after the Sun SPARCstation IPX. `main.c` builds a
decimal string with `ipx_itoa()`, adds up two of its digit characters with `ipx_abs()`, then
copies and compares a string with `ipx_memset()`/`ipx_strcpy()`/`ipx_strcmp()`.

- `make` compiles `main.c` to a COFF object (`--target=sparc --format=coff`), builds `ipx.lib` via
  a sub-make in `src/rt/ipx/`, and links both into a flat `main.raw` (`--format=raw`) - the
  linker's synthesized `_start` calls `main()` and halts, leaving its return value in `%o0`.
- `make test` runs `main.raw` under `qemu-system-sparc -M none -cpu Fujitsu-MB86904` (the same
  bare machine `tests/run_tests.sh --target=sparc` uses, since neither the real IPX's sun4c
  MMU/SBus hardware nor its PROM is modeled - see `docs/platforms.md`'s `sparc`/`ipx` entries)
  and checks that `main` returns 94.
