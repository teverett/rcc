# 6502-asm-input

Demonstrates compiling a `.s` file directly: `main.s` is handed straight to
`--target=6502`'s in-process assembler, with no C frontend, IR, or codegen
pass involved (see `docs/using.md`'s own `.s` entry and `docs/asm.md` for
the grammar it's written in).

`main.s` is `main.c`'s own generated assembly - produced once with
`rcc --target=6502 --format=asm main.c` and checked in verbatim - so this
example builds the exact same `main.bin` the `main.c` -> `.o` -> link
pipeline the other `6502-*` examples use would, just in one step and
without the C source.

`--format=asm` (not `--dump-asm` on a separately-compiled, `--format=coff`
object) is what generates a self-contained `.s`: `org`/the `ptr`/`ac`/`bc`/
etc. scratch-cell equates and the `_start` entry sequence are all whole-
program constructs, only emitted when compiling as one complete program
rather than one object among several meant for a later `--link` step.

`make` assembles `main.s` straight to `build/main.bin`, a flat binary with
no OS or C library - same as `6502-freestanding`'s own `main.bin`, just
built from its generated assembly text instead of from C. `make test` runs
it in py65's 6502 MPU core the same way, confirming it returns 7.
