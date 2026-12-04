# ns32k-freestanding

Compiles and links `main.c` as a freestanding (bare-metal) binary for the `ns32k` target
(National Semiconductor NS32016/NS32032/NS32332/NS32532), producing a flat `main.bin` with no OS
or C library.

`make` runs the two-step compile then link pipeline used for freestanding targets, both steps as
`--platform=ns32k-raw` - the compile step assumes `coff` automatically since no `--link` is given
yet (see `docs/using.md`'s own `--platform` entry).

`main.bin` is meant to be loaded at address 0, where a Series 32000 CPU starts executing after
reset: its entry sequence sets the stack pointer to 0x100000, calls `main()`, and then idles in a
`wait` loop with `main()`'s result (45) in `r0`.

No verified NS32000 emulator is available to this project (neither qemu nor open-simh models the
Series 32000), so `make test` only checks that the link succeeds and that the image starts with
the entry sequence; it doesn't run the program. See `docs/known-bugs.md`.
