# z80-msx

An MSX "hello world": switches to the 40x24 text mode, sets white-on-black colors and prints
`HELLO, WORLD!` through `src/rt/msx/`, a runtime library that reaches the hardware through
documented MSX BIOS entry points (see `src/rt/msx/msx.h`).

## Building

```
make                       # produces build/main.msx, a padded cartridge image
make build/main.raw        # the same program, unpadded
make test                  # runs build/main.raw on tests/msx_sim.py
```

`--platform=z80-msx-msxrom` links the program as a cartridge at `$4000`: the `"AB"` header with
an INIT vector the BIOS calls during its cartridge scan, then an entry sequence that sets the
stack below the BIOS work area at `$F380`, clears RAM from `$C000`, copies initialized globals
into it and calls `main` (see `src/codegen/z80/Z80MsxEntry.h`). Code and constant data stay in the
cartridge ROM; globals and the compiler's scratch cells live in RAM from `$C000`.

The `msxrom` format pads the linked image with `$FF` up to the nearest standard cartridge size
(8/16/32 KiB, see `src/fileformat/msxrom/MsxRomFormat.h`); `--platform=z80-msx-raw` is the same
bytes without the padding.

## Testing without a BIOS ROM

No MSX BIOS ROM image is bundled with this project. `test.py` runs the program on
`tests/msx_sim.py`, which models the MSX memory map (ROM writes are counted) and stands in for
each BIOS routine with its documented register interface and effect, so it checks the program's
calls and their arguments, not a real BIOS's output.
