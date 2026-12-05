# k-i386

Compiles `main.k` (see [`docs/k-language.md`](../../docs/k-language.md)) as a
freestanding `i386` binary - no OS, no BIOS, no boot sector.

- `main.k` exercises a generic class (`Box<int32>`), a plain class with a
  method, array indexing, and recursion (K has no loop statement) - K has no
  preprocessor/`extern` and no I/O of any kind, so the result is handed back
  as `main()`'s own return value instead of printed.
- `make` compiles it with `--target=i386 --format=raw`, a real Multiboot
  image (`I386Codegen.cpp`'s own `generate()`) - `build/main.bin`.
- `make test` boots `build/main.bin` under `qemu-system-i386 -kernel`, which
  lands it running in 32-bit protected mode directly (no boot
  sector/BIOS of this program's own involved, unlike `../i386-pcbios`), then
  reads `main()`'s return value back out of register `EAX` once the program
  settles into the linker's own halt loop - see `test.py` and
  `tests/run_tests.sh`'s own `check_i386()`. Skips gracefully if
  `qemu-system-i386` isn't installed.
