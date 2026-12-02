# z80-gamegear

A Sega Game Gear example: sets up Mode 4 with `src/rt/gamegear/`, loads a two-colour palette and
one tile pattern, draws a row of 20 tiles (160 pixels, the width of the LCD),
and starts a 440 Hz tone on both stereo channels. A global counts the tiles drawn and `main`
returns it, which only works because `--target=z80-gamegear` keeps globals in the console's RAM
at `$C000`.

## Building

```
make                       # produces build/main.gg, a padded TMR SEGA cartridge image
make build/main.raw        # the same program, unpadded
make test                  # runs build/main.raw on tests/gamegear_sim.py
```

## Testing

There is no Game Gear emulator in CI. `test.py` runs `build/main.raw` on `tests/gamegear_sim.py`,
an independent Z80 core (`z80-python`) with a model of the Game Gear's memory map, VDP and sound
chip, and checks the name table, pattern, palette and tone it leaves behind, and that the program
never wrote to ROM.
