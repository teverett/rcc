# z80-lynx

A Camputers Lynx example: writes two CRTC registers and one byte to the sound DAC, via
`src/rt/lynx/`'s port-mapped CRTC/sound/keyboard runtime library.

## Building

```
make                # produces build/main.raw, linked at $6000 - the one bank code
                     # camplynx.cpp confirms is contiguous, read/write RAM at the Lynx's own
                     # power-on-reset state (see
                     # src/linker/factory/LynxLinkerFactory.h's own header comment)
```

`--format=raw` is the only format this target offers (like `z80-mtx`/`z80-sordm5`; see
`docs/using.md`'s own `--format` row) - there's no byte-exact native Lynx tape/disk container
documented in any source consulted (see `src/rt/lynx/lynx.h`'s own header comment), so loading
`build/main.raw` at `$6000` into an emulator or real machine is left to whatever the loader
already provides.

## Why no real hardware to test against

Same situation `../z80-mtx/README.md` describes: no Camputers ROM dump or primary hardware
manual is bundled with this project to run against, so CI instead loads `build/main.raw` into an
independent Z80 core (`z80-python`) with a small synthetic CRTC/sound model standing in for the
real chips, using the port numbers `src/rt/lynx/lynx.h`'s own header comment documents (taken
from MAME's own machine driver, `src/mame/camputers/camplynx.cpp`).
