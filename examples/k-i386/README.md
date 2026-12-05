# k-i386

Compiles three standalone K programs (see
[`docs/k-language.md`](../../docs/k-language.md)) as freestanding `i386`
binaries - no OS, no BIOS, no boot sector.

- K is fully OO (see `docs/k-language.md`): nothing lives at top level
  besides a class, so every program's entry point is the `main` method
  of a class named `Application` - `KFrontend.cpp`'s own
  `buildEntryPoint` synthesizes the real free `main` every `Codegen`
  looks for around an auto-built `Application` instance.
- `main.k` exercises a generic class (`Box<int32>`), a plain class with a
  method, array indexing, `foreach` (K's only loop - see
  `docs/k-language.md`'s "foreach" - everything else still has to be
  written as recursion), an unqualified call inside a method (sugar
  for `this.method(...)`), recursion, and an inline `asm { mov eax,
  eax }` block (see `docs/k-language.md`'s "Inline asm" - i386-specific
  by construction, same escape hatch C's own `asm { }` is, here just a
  real no-op).
- `string.k` shows how a "string" has to be built in K, which has no
  char/string literals and no built-in string type: a fixed-capacity `int8`
  array plus an explicit length, each byte set one at a time by its own
  ASCII code, summed by a method that recurses on `this`.
- `list.k` shows a templatized container, `List<T>`: a fixed-capacity array
  field of the type parameter plus a length (`len = 0`), `push`/`get`/`set`,
  and a recursive `sum()` (so `T` has to be scalar - a method can't return a
  class type, same reason `sum()` can't take one by value). `main()`
  instantiates it twice, `List<int32>` and `List<int8>`, each monomorphized
  onto its own struct and methods (see `KFrontend.cpp`'s own header comment)
  - genuinely separate generated code, not one shared by a runtime tag
  check. **K has no constructors**, but `len`'s own `= 0` is its default
  value: declaring a `List<T>` local applies it automatically (see
  `docs/k-language.md`'s "Class field defaults") - the whole reason that
  feature exists is `push()` reading its target index out of uninitialized
  stack garbage the one time this example's own `len` was left to the
  caller to zero by hand.
- None of these are linked together - KFrontend.cpp scopes a file's classes
  to that file alone, so each `.k` file here is its own complete program.
- K has no preprocessor/`extern` and no I/O of any kind, so each program
  hands its result back as its own `main()`'s return value instead of
  printing it.
- `make` compiles all three with `--target=i386 --format=raw`, each a real
  Multiboot image (`I386Codegen.cpp`'s own `generate()`) - `build/main.bin`,
  `build/string.bin`, and `build/list.bin`.
- `make test` boots each one under `qemu-system-i386 -kernel`, which lands it
  running in 32-bit protected mode directly (no boot sector/BIOS of its own
  involved, unlike `../i386-pcbios`), then reads its own `main()`'s return
  value back out of register `EAX` once the program settles into the
  linker's own halt loop - see `test.py`/`test_string.py`/`test_list.py` and
  `tests/run_tests.sh`'s own `check_i386()`. Skips gracefully if
  `qemu-system-i386` isn't installed.
