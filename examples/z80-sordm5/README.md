# z80-sordm5

A Sord M5 example: writes the bytes `1, 2, 3, 4` into VRAM and one byte to the SN76489 sound
chip, via `src/rt/sordm5/`'s port-mapped VDP/sound/keyboard runtime library.

Unlike `../z80-coleco/`, a Sord M5 cartridge has no BIOS-left text mode/font to rely on (see
`src/rt/sordm5/sordm5.h`'s own header comment for why), so this writes a byte-exact pattern
instead of readable text - the same reason `../z80-sms/` and `../z80-gamegear/` do.

## Building

```
make                # produces build/main.raw, linked at $2000 - the M5's own fixed cartridge
                     # ROM window
```

There's no cartridge header to write: the M5's monitor ROM jumps straight to $2000 on reset with
no signature to check first (see `src/linker/factory/SordM5LinkerFactory.h`'s own header
comment), so `--format=raw` already produces exactly what a real cartridge's ROM holds.

## Why no real hardware to test against

Same situation as `../z80-sms/README.md` describes: no Sord M5 ROM/BIOS dump is bundled with
this project to run against, so CI instead loads `build/main.raw` into an independent Z80 core
(`z80-python`) with a small synthetic VDP/sound model standing in for the real chips.
