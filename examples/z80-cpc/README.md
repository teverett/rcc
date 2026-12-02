# z80-cpc

A "hello world" for the Amstrad CPC (464/664/6128, 64K), built against the
same `--target=z80` every other z80 platform here uses (see
`docs/platforms.md`'s own `amstrad cpc` entry for why there's no
separate target - the CPC's free RAM window comfortably contains plain
`z80`'s own default link base, `$8000`).

Sets screen mode 2 (640x200, 2 pens), two ink colors and the border via
the Gate Array (`src/rt/cpc/cpc.h`'s `cpc_set_mode()`/`cpc_set_pen()`),
clears the screen, then plots an "X" shape directly into screen memory. No
firmware routine is called - see `src/rt/cpc/cpc.h`'s header comment for
what the runtime covers (modes 0-2 pixels, the keyboard matrix, PSG
registers) and its limits: the first port access disables interrupts (the
firmware's interrupt handler would otherwise undo the mode and ink
changes), and the pixel functions leave the last 512 bytes of screen
memory alone because this backend's Z80 stack starts at `$FF00` (see
`docs/known-bugs.md`).

## Building

```
make                       # produces build/main.bin, a real AMSDOS binary file
make build/main.raw        # the same program, unwrapped (no AMSDOS header)
```

`--platform=z80-amsdos` links the same way every other `z80` program
does; `--format=amsdos` just wraps the result in the real 128-byte
AMSDOS header every CPC disk/tape binary carries (see `../../src/
fileformat/amsdos/AmsdosFormat.h`) - the convention AMSDOS's own `LOAD`/
`RUN` and most CPC emulators read to find the program's own load/entry
address. Getting `build/main.bin` onto a real/emulated disk still needs
an external disk-image tool to inject it as a catalog entry, the same
caveat `../z80-trs80/`'s `.CMD` file and `../6809-coco/`'s `.decb` file
both have.

## Testing

No CPC firmware or emulator is bundled with this project. `make test`
links `build/main.raw` (the bytes `main.bin` wraps) and runs it on
`tests/cpc_sim.py`, a z80-python core with the CPC's upper-byte I/O
decoding, Gate Array, ROM overlays and a stand-in for the firmware's
interrupt handler, then checks the mode, pens, border and plotted pixels.
`tests/run_cpc_rt_tests.sh` covers every function in `src/rt/cpc/` the
same way.
