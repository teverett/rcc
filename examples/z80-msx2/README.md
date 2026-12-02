# z80-msx2

An MSX2 "hello world": prints `HELLO, WORLD!` via `src/rt/msx/`'s MSX1 BIOS calls (inherited
unchanged - see `src/rt/msx2/msx2.h`'s own header comment for why they're reproduced rather than
shared), then calls `msx2_set_palette()`, a SUB-ROM routine only present on MSX2 and up, to show
the MSX2-only half of the runtime working too.

## Building

```
make                       # produces build/main.msx, a padded cartridge image
make build/main.raw        # the same program, unpadded (no standard-size rounding)
```

`--platform=z80-msx2-msxrom` links against the same MSX cartridge entry object `--target=z80-msx`
uses (an `"AB"` signature and an INIT vector the BIOS reads during its own cartridge scan - see
`src/linker/factory/MsxLinkerFactory.cpp`'s own header comment) - MSX2 cartridges use the
identical convention, so there's no separate z80-msx2 linker factory.

## Why no real BIOS to test against

There's no MSX2 BIOS ROM dump bundled with this project (shipping one would mean bundling
copyrighted firmware). CI instead loads `build/main.raw` into an independent Z80 core
(`z80-python`), patches each BIOS entry point under test with a bare `RET`, and checks that this
program's own code sets up the documented calling convention and calls the documented address, in
the documented order - not that a real BIOS then does the right thing with it. `msx2_set_palette()`
reaches SETPLT (SUB-ROM `$014D`) through EXTROM (`$015F`, MAIN-ROM) - this example's `test.py`
patches EXTROM itself, since that's the one address a cartridge actually `call`s directly; SETPLT
is never mapped into memory in this test at all, the same way a real BIOS's SUB-ROM never is
without a real MSX2 running it.
