# 6809-vectrex

A GCE Vectrex cartridge, compiled and linked against `src/rt/vectrex/` (see that directory's
`vectrex.h`). Every frame it advances the BIOS power-on tune, waits for the frame
(`vectrex_wait_recal()`), reads the buttons, prints "HELLO VECTREX" and draws a 40-unit square
from a vector list. Holding button 1 on controller 1 raises the brightness. Everything is drawn
through BIOS routines; the Vectrex has no video RAM, the display being an analog vector CRT the
BIOS drives in real time.

`make` compiles `main.c` on its own (`--platform=6809-vectrex-raw`, which assumes `coff` since no
`--link` is given yet - see `docs/using.md`'s `--platform` entry), builds (or reuses)
`src/rt/vectrex/vectrex.lib` with that directory's Makefile, then links the two into
`build/main.rom`, a Vectrex cartridge ROM image starting with the BIOS-required "g GCE" header
(see `../../src/fileformat/vectrex/VectrexFormat.h`).

`make test` runs `test.py`, which executes the cartridge on `tests/vectrex_sim.py` for three frames
and checks the BIOS calls it makes. That simulator models the BIOS with stand-ins that check each
routine's documented entry conditions, so it verifies the calling sequences, not the picture or
sound a real Vectrex produces. On real hardware the program is also affected by the
`6809-vectrex` globals-in-ROM entry in `docs/known-bugs.md`.
