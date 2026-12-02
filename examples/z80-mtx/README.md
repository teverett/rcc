# z80-mtx

A Memotech MTX example: writes the bytes `1, 2, 3, 4` into VRAM and one byte to the SN76489A
sound chip, via `src/rt/mtx/`'s port-mapped VDP/sound/keyboard runtime library.

## Building

```
make                # produces build/main.raw, linked at $4000 - the start of RAM on every
                     # documented MTX configuration (see
                     # src/linker/factory/MtxLinkerFactory.h's own header comment)
```

`--format=raw` is the only format this target offers (like `z80-sordm5`/`z80-kaypro`; see
`docs/using.md`'s own `--format` row) - there's no byte-exact native MTX tape/disk container
documented in any source consulted (see `src/rt/mtx/mtx.h`'s own header comment), so loading
`build/main.raw` at `$4000` into an emulator or real machine is left to whatever the loader
already provides.

## Why no real hardware to test against

Same situation `../z80-sordm5/README.md` describes: no Memotech ROM/BIOS dump or primary
hardware manual is bundled with this project to run against, so CI instead loads `build/main.raw`
into an independent Z80 core (`z80-python`) with a small synthetic VDP/sound model standing in
for the real chips, using the port numbers `src/rt/mtx/mtx.h`'s own header comment documents
(taken from the MEMU emulator's own source).
