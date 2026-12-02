# 6809-coco

A "hello world" for the TRS-80 Color Computer (CoCo), compiled and linked
against `src/rt/coco/` (see that directory's own `coco.h`/`coco.c`): clears
the 32x16 text screen and prints `HELLO, WORLD!` centered on row 7, via
direct stores into video RAM (`$0400`-`$05FF`) rather than any ROM/BASIC
call.

`make` runs the three-file pipeline: `main.c` compiles on its own
(`--platform=6809-raw`, which assumes `coff` since no `--link` is given
yet - see `docs/using.md`'s own `--platform` entry),
`src/rt/coco/coco.lib` is built (or reused) via that directory's own
Makefile, then the two combine via `--link` into both
`build/main.raw` (a flat binary, useful for feeding to any tool that
loads raw bytes at a fixed address) and `build/main.decb` (the real
CoCo `LOADM`/`CLOADM` load-module byte stream - see
`../../src/fileformat/decb/DecbFormat.h`), ready for a real CoCo's
`LOADM`/`EXEC` or `CLOADM`/`EXEC` from cassette.

`make test` runs `build/main.raw` on `tests/coco_sim.py` (this project's
own MC6809 core, `tests/m6809_cpu.py`, plus a model of the CoCo's PIAs,
SAM and the state Color BASIC leaves after `LOADM`/`EXEC`, with its 60Hz
IRQ firing) and checks the screen contents (`test.py`).
