# 68000-freestanding

Same `main.c` as m30626fjpfp-freestanding/6502-freestanding, but compiled and
linked as a freestanding (bare-metal) binary for the `68000` target instead,
producing a flat `main.bin` with no OS or C library.

`make` runs the two-step compile then link pipeline used for freestanding
targets, both steps as `--platform=68000-raw` - the compile step assumes
`coff` automatically since no `--link` is given yet (see `docs/using.md`'s
own `--platform` entry).

Since `main.bin` has no OS to run it on, CI verifies it with
`qemu-system-m68k -M none -cpu m68000` instead: a bare CPU that boots
`main.bin` from a real cold reset, the way it would on actual 68000
silicon. The image's own first two longwords are a reset vector table
(initial SSP, then initial PC); QEMU's `-M none` board loads the image at
address 0 and honors that table directly, with no PC-forcing trick
needed, then runs until `main()`'s return value can be read back out of
register `D0` (see `tests/run_tests.sh`'s `check_68000()`).
