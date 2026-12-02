# 8086-msdos

A "hello world" for MS-DOS, compiled and linked against `src/rt/msdos/`
(see that directory's own `msdos.h`/`msdos.c`): prints `HELLO, WORLD!` via
`INT 21h` function `09h` (`dos_print()`), the same way any real DOS
program does.

`make` runs the two-file pipeline: `main.c` compiles on its own
(`--platform=8086-dos-raw`, which assumes `coff` since no `--link` is
given yet - see `docs/using.md`'s own `--platform` entry),
`src/rt/msdos/msdos.lib` is built (or reused) via that directory's own
Makefile, then the two combine via `--link --platform=8086-dos-raw`
into `build/main.com` - DOS's own `.com` convention has no header of its
own, so `raw`'s plain bytes, loaded/entered
at `0x100` (see `docs/platforms.md`'s own `8086-dos` entry), are already a
real, directly-runnable `.com` file. Run it under DOSBox-X, a `dosemu`
install, or real MS-DOS (`main.com` at the DOS prompt). `make test` only
checks that `main.com` was built; the library itself is exercised under
DOSBox-X by `tests/run_msdos_rt_tests.sh`.
