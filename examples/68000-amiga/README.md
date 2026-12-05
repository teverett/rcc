# 68000-amiga

A "hello world" for the Commodore Amiga, compiled and linked against
`src/rt/amiga/` (see that directory's own `amiga.h`/`amiga.c`): opens
`dos.library` and writes `Hello, Amiga!` to the program's own CLI/Shell
output stream, through `dos.library`'s `Write()` call rather than any
direct hardware access.

`make` runs the three-file pipeline: `main.c` compiles to a relocatable
object (`--target=68000-amiga --format=coff`, since AmigaOS's own `hunk`
executable format is link-output-only - see
`../../src/fileformat/amigahunk/AmigaHunkFormat.h`), `src/rt/amiga/amiga.lib`
is built (or reused) via that directory's own Makefile, then the two
combine via `--link --format=hunk` into `build/main.hunk`, a real
single-hunk AmigaOS executable `LoadSeg()` (and every Amiga emulator)
reads directly - ready to run from an AmigaDOS Shell or Workbench icon.

`make test` only confirms the compile-then-link pipeline succeeds and
produces a non-empty executable: no usable Amiga emulator is wired into
this project (see `docs/known-bugs.md`), so execution is unverified.
