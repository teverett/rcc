# tms9900-ti994a

A "hello world" for the TI-99/4A, built against `--target=tms9900` (see
`docs/platforms.md`'s `tms9900` entry for the backend and the
`src/rt/ti994a/` runtime).

Sets the TMS9918A VDP to Graphics Mode I with the runtime's font loaded,
clears the screen, then prints `HELLO, WORLD!` at row 10, column 9. The
program starts at rcc's own `_start`, not through the console's
cartridge boot, so `ti_vdp_init_text_mode()` comes first.

## Building

```
make                # produces build/main.raw
make test           # runs it on tests/tms9900_sim.py and checks the screen
```

Assumes the 32K memory expansion is present (low 8K at `$2000`-`$3FFF`,
high 24K at `$A000`-`$FFFF`); the image loads at `$2000` and must end by
`$3FFF`. `--format=raw` is the only output: no TI-99/4A cartridge or disk
container format is implemented.
