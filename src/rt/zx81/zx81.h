#ifndef RCC_RT_ZX81_H
#define RCC_RT_ZX81_H

// ZX81 (16K) runtime for rcc's `--target=z80-zx81`.
//
// Sources: the ZX81 BASIC Programming manual (Steven Vickers, Sinclair Research), chapter 27
// ("Organization of memory") and chapter 28 ("The system variables"); "The Complete Timex TS1000
// / Sinclair ZX81 ROM Disassembly" (Ian Logan and Frank O'Hara); and Martin Korth's "nocash"
// ZX80/ZX81 specifications (zxdocs).
//
// Execution environment. A program is loaded below $8000 and started from BASIC with USR (see
// src/linker/factory/Zx81LinkerFactory.h). In SLOW mode the ROM's NMI handler ($0066) ends each
// blank period with `JP (IX)`, resuming its display routine through an address it keeps in IX
// (DISPLAY-3 at $0292 loads it with `POP IX`). Compiled code uses IX as its frame pointer, so C
// code only runs in FAST mode: the entry object switches to FAST before `main` and back to SLOW
// after it if BASIC was in SLOW mode. IY ($4000, the system variables) and I ($1E, the ROM
// character set) are left as BASIC set them; the ROM routines called below index CDFLAG and
// MARGIN through IY.
//
// Display. The screen is drawn by the ROM from the display file addressed by the D_FILE system
// variable ($400C): a NEWLINE byte ($76), then 24 lines, each a run of character codes ended by
// NEWLINE. When RAMTOP is under 3 1/4K above $4000 the ROM's CLS builds a collapsed file (25
// NEWLINEs, lines grow as BASIC prints); otherwise every line holds 32 characters. The functions
// here write only into character cells that already exist, so they never move the display file
// or BASIC's program and variables around it. Character codes 0-63 are the ZX81 character set
// (not ASCII); setting bit 7 shows the same character inverted. Rows 22 and 23 are the lower
// screen BASIC uses for its report line when the program returns.
//
// The display is only drawn while SLOW mode runs. `zx81_show()` runs SLOW mode for a number of
// frames from inside an `asm` block that saves the C frame pointer, lets the ROM own IX for the
// duration, and restores it after switching back to FAST.
//
// Keyboard. `zx81_key_row()` reads port $FE with the half-row select byte on the upper address
// byte, as the ROM's own KEYBOARD routine ($02BB) does. In FAST mode the same read also starts the
// vertical sync pulse, which only matters while a picture is being drawn.
//
// Not covered: the `.p` tape format and the ROM's SAVE/LOAD (SAVE writes $4009 up to E_LINE,
// which excludes memory above RAMTOP where a program here is loaded, and a REM line, the usual
// place for machine code inside the saved area, may not contain $76); driving the printer port
// ($FB) directly, whose output bits other than bit 7 (pixel) are undocumented in every source
// consulted; LPRINT-style character output, which goes through BASIC's print-channel state;
// sound (the ZX81 has none); bitmap graphics (the display is character cells only).

#define ZX81_ROWS 24
#define ZX81_COLS 32
#define ZX81_INVERSE 128

// Runs SLOW mode (ROM $0F2B) for `frames` display frames, counted by the ROM's FRAMES system
// variable ($4034), then returns to FAST mode (ROM $0F23).
void zx81_show(unsigned int frames);
// Reads keyboard half-row 0-7 raw: bits 0-4 are that row's five keys (0 = pressed), bits 5-7 set.
unsigned char zx81_key_row(unsigned char row);
// Converts an ASCII character to its ZX81 character code; lower-case letters map to upper case
// and characters with no ZX81 glyph map to '?' (15).
unsigned char zx81_char_code(unsigned char c);
// Address of the display file cell at `row`, `col`, or 0 when the display file has no cell there.
unsigned int zx81_cell(unsigned char row, unsigned char col);
// Stores a ZX81 character code at `row`, `col`. Returns 1, or 0 when that cell doesn't exist.
unsigned char zx81_put_code(unsigned char row, unsigned char col, unsigned char code);
// Writes ASCII string `s` from `row`, `col`, converting each character with zx81_char_code() and
// stopping at the end of the line. Returns the number of characters written.
unsigned char zx81_print_at(unsigned char row, unsigned char col, const char *s);
// Sets every existing character cell of the display file to space (code 0).
void zx81_cls();
// Prints the top 22 rows of the display file on the ZX Printer through the ROM's COPY routine
// ($0869), which returns at once when port $FB bit 6 reports no printer. Pressing BREAK during the
// copy makes the ROM stop with report D and return to BASIC, ending the program.
void zx81_copy();
// RAMTOP system variable ($4004): the first address above BASIC's memory.
unsigned int zx81_ramtop();

#endif
