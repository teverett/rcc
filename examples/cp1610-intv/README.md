# cp1610-intv

A "hello world" for the Mattel Intellivision, compiled and linked against
`src/rt/intv/` (see `intv.h`): it selects Color Stack mode, sets the border
and color stack, fills BACKTAB with blank cards, prints "HELLO WORLD" from
the GROM font, defines a GRAM card and shows it next to a Colored Squares
card, places MOB 0, starts a tone on PSG channel A and enables the display.

`make` compiles `main.c` on its own (`--platform=cp1610-intv-raw`, a COFF
object), builds or reuses `src/rt/intv/intv.lib` through that directory's
Makefile, and links the two with `--link --platform=cp1610-intv-intvbin`
into `build/main.bin`, an Intellivision cartridge image at $5000 (see
`../../src/fileformat/intvbin/IntvBinFormat.h`).

`make test` runs the image on `tests/cp1610_sim.py --machine=intv`, a CP1610
simulator with the Intellivision memory map, and compares main's return
value and the BACKTAB, GRAM, STIC and PSG words it wrote with the expected
ones. The image starts with code rather than the EXEC's cartridge header,
so it runs on the simulator but not on a real console (see
`docs/known-bugs.md`).
