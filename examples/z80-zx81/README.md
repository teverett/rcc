# z80-zx81

A "hello world" for a 16K ZX81, built with `--target=z80-zx81` against
`src/rt/zx81/`. It clears the display file, writes `HELLO FROM RCC` and an
inverse `Z` into it, shows the screen for 50 frames, then returns keyboard
half-row 5 to BASIC as the `USR` result.

## Building

```
make                # produces build/main.raw, linked at $6000
```

## Running on a ZX81

Reserve the top 8K from BASIC, load `build/main.raw` at 24576 (with an
emulator's memory-load feature or a loader of your own), then call it:

```
POKE 16388,0
POKE 16389,96
NEW
PRINT USR 24576
```

The program switches to FAST mode while it runs and back to SLOW mode
before returning if BASIC was in SLOW mode; see `docs/platforms.md`'s
`z80-zx81` entry for why.

## Testing

`make test` runs `build/main.raw` on `../../tests/zx81_sim.py` (z80-python
with a 16K ZX81 memory map and stand-ins for the ROM's FAST/SLOW entry
points) and checks the display file, that the display ran during
`zx81_show()`, and the returned keyboard value. No ZX81 ROM or emulator is
run.
