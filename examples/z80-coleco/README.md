# z80-coleco

A ColecoVision "hello world": sets up Graphics Mode I and enables the display, clears the 32x24
text screen, then prints `HELLO, WORLD!` at row 10, column 9, via `src/rt/coleco/` - a runtime
library that reaches the TMS9928A VDP, the controller ports and the SN76489 sound chip through
the Z80's `IN`/`OUT` instructions (see `src/rt/coleco/coleco.h`'s header comment).

## Building

```
make                       # produces build/main.col, a padded cartridge image
make build/main.raw        # the same program, unpadded (no standard-size rounding)
make test                  # runs build/main.raw on tests/coleco_sim.py
```

`--platform=z80-coleco-colecorom` (used for both the compile step, where it assumes `coff` since
no `--link` is given yet, and the `--link` step itself - see `docs/using.md`'s `--platform`
entry) compiles with the Z80 backend's ColecoVision variant, which keeps every writable global
and scratch cell in the console's 1KB of RAM instead of the cartridge ROM, and links against a
ColecoVision entry object: the cartridge header the BIOS reads before jumping to the program
(see `src/codegen/z80/Z80ColecoEntry.h`) instead of TRS-80's plain `call fn_main; halt`.

The `colecorom` format pads the linked image with `$FF` up to the nearest standard cartridge
size (8/16/24/32 KiB - see `src/fileformat/colecorom/ColecoRomFormat.h`);
`--platform=z80-coleco-raw` is the same bytes without that padding, which is what `make test`
runs.

## Testing without a BIOS

No ColecoVision BIOS image is bundled with this project, so the program can't be booted the way
real hardware boots it. `test.py` runs it on `tests/coleco_sim.py` instead: z80-python's Z80
core with the console's memory map (writes to ROM are ignored and counted, as on real
hardware), a TMS9928A VDP model, the sound chip and both controllers, starting the cartridge
through its START_GAME pointer the way the BIOS does. It checks the name-table bytes, that the
display was enabled, and that nothing was written to ROM.
