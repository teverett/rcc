# z80-sms

A Sega Master System example: sets up Mode 4 with `src/rt/sms/`, blanks the leftmost column,
loads a two-colour palette and one tile pattern, draws a row of 32 tiles across the screen, and
starts a 440 Hz tone. A global counts the tiles drawn and `main` returns it, which only works
because `--target=z80-sms` keeps globals in the console's RAM at `$C000`.

## Building

```
make                       # produces build/main.sms, a padded TMR SEGA cartridge image
make build/main.raw        # the same program, unpadded
make test                  # runs build/main.raw on tests/sms_sim.py
```

## Testing

There is no Master System emulator in CI. `test.py` runs `build/main.raw` on `tests/sms_sim.py`,
an independent Z80 core (`z80-python`) with a model of the Master System's memory map, VDP and
sound chip, and checks the name table, pattern, palette and tone it leaves behind, and that the
program never wrote to ROM.
