#ifndef RCC_RT_APPLE2_H
#define RCC_RT_APPLE2_H

// Apple ][ runtime library for rcc's 6502 backend (--target=6502).
//
// Calls into the Apple ][ Monitor ROM ($F800-$FFFF), the Applesoft ROM's
// hi-res graphics routines and the soft switches at $C000-$C07F; the ProDOS 8
// MLI wrappers are in apple2_prodos.h. All of them use register-based calling conventions
// unrelated to rcc's own, so every wrapper stages its arguments/results
// through the globals `rt_a`/`rt_x`/`rt_y` immediately around an
// `asm { ... }` block: a C local/parameter has no fixed address an asm
// block's literal text could name, only a global does (see
// M6502Codegen.h's `label()`). The in-process 6502 assembler has no
// TAX/TAY/TXA/TYA/STX or indexed modes, so a routine that returns its result
// in X (GETLN's line length, for example) can't be read back directly.
//
// Include this file directly (`#include "apple2.c"`) for a single-file
// `--format=raw` build, or compile apple2.c on its own and `--link` it
// against a separately-compiled program (`--format=coff`/`elf`/`aout`).
// rcc's linker keeps or drops whole objects, so the ProDOS wrappers live in
// their own object and a program that doesn't use them doesn't carry them.
//
// Addresses passed as `int` are untyped addresses (see docs/language.md's
// "a plain `int` used as an untyped address"), not typed pointers.

// The address `p` points at, as an untyped address.
int a2_addr(unsigned char *p);

// ---------------------------------------------------------------------------
// Text output and input, via the Monitor ROM.

// Prints one character via COUT ($FDED), through the $36/$37 output hook.
// Bit 7 is set first: the Monitor treats a byte with bit 7 clear as inverse/
// flashing text or a control code.
void a2_cout(unsigned char c);
// Prints a NUL-terminated string one character at a time via a2_cout().
void a2_puts(char *s);
// Moves the cursor to the start of the next line, via CROUT ($FD8E).
void a2_crout();
// Clears to the end of the current line, then does a2_crout(), via CROUT1
// ($FD8B).
void a2_crout1();
// Prints one character directly to the screen, bypassing the output hook,
// via COUT1 ($FDF0). Same bit-7 convention as a2_cout().
void a2_cout1(unsigned char c);
// Prints a byte as two hex digits, via PRBYTE ($FDDA).
void a2_prbyte(unsigned char b);
// Prints a nibble (low 4 bits of `n`) as one hex digit, via PRHEX ($FDE3).
void a2_prhex(unsigned char n);
// Prints a 16-bit value as four hex digits, high byte first, via PRNTAX
// ($F941): A = high byte, X = low byte.
void a2_prntax(int v);
// Prints three blanks, via PRBLNK ($F948).
void a2_prblnk();
// Prints `n` blanks (0 prints 256), via PRBL2 ($F94A): X = n.
void a2_prbl2(unsigned char n);
// Prints "ERR" and rings the bell, via PRERR ($FF2D).
void a2_prerr();
// Rings the bell, via BELL ($FF3A).
void a2_bell();

// Waits for and returns one keystroke (bit 7 set), via RDKEY ($FD0C), which
// shows a cursor and reads through the $38/$39 input hook.
unsigned char a2_rdkey();
// Like a2_rdkey(), but ESC starts a cursor-movement escape sequence, via
// RDCHAR ($FD35).
unsigned char a2_rdchar();
// Waits for and returns one keystroke straight from the keyboard, via KEYIN
// ($FD1B). KEYIN writes A back to the screen at (BASL),CH before returning,
// so this loads the character already under the cursor into A first.
unsigned char a2_keyin();

// Reads one line of keyboard input via GETLN ($FD6A): shows the PROMPT ($33)
// character, echoes keystrokes, and supports the line-editing keys. The
// Monitor writes the line into its buffer at $200-$2FF, one byte per
// character with bit 7 set, terminated by $8D (carriage return). That page
// is also the bottom of rcc's frame stack, so the wrapper saves it first,
// then copies the line to its own buffer and restores the page; read the
// line with a2_getln_char().
void a2_getln();
// Same as a2_getln(), but outputs a carriage return first, via GETLNZ ($FD67).
void a2_getlnz();
// Same as a2_getln(), but without the prompt character, via GETLN1 ($FD6F).
void a2_getln1();
// Sets the prompt character GETLN shows (PROMPT, $33). Bit 7 is set first.
void a2_set_prompt(unsigned char c);
// Returns character `i` of the line the last a2_getln()/a2_getlnz()/
// a2_getln1() read, with bit 7 cleared; the line ends at the first 13
// (carriage return).
unsigned char a2_getln_char(unsigned char i);

// ---------------------------------------------------------------------------
// Text screen, cursor and window.

// Clears the text window and homes the cursor, via HOME ($FC58).
void a2_home();
// Resets text mode, page 1, the full 40x24 window and normal video setup
// done at power-up, via INIT ($FB2F).
void a2_init();
// Moves the cursor to text row `row` (0-based, absolute), via TABV ($FB5B),
// which stores A into CV ($25) and recomputes the row's base address.
void a2_vtab(unsigned char row);
// Moves the cursor to column `col` (0-based, relative to the window's left
// edge) by storing it into CH ($24).
void a2_htab(unsigned char col);
// a2_htab(col) followed by a2_vtab(row).
void a2_gotoxy(unsigned char col, unsigned char row);
// The cursor's column (CH, $24) and row (CV, $25).
unsigned char a2_cursor_col();
unsigned char a2_cursor_row();
// Sets the text window: WNDLFT ($20) = left, WNDWDTH ($21) = width, WNDTOP
// ($22) = top, WNDBTM ($23) = bottom (one past the last row), then moves the
// cursor to the window's top row.
void a2_setwnd(unsigned char left, unsigned char width, unsigned char top, unsigned char bottom);
// Clears from the cursor to the end of the current line, via CLREOL ($FC9C).
void a2_clreol();
// Clears from the cursor to the end of the window, via CLREOP ($FC42).
void a2_clreop();
// Scrolls the text window up one line, via SCROLL ($FC70).
void a2_scroll();
// Sets inverse / normal video text, via SETINV ($FE80) / SETNORM ($FE84).
void a2_setinv();
void a2_setnorm();
// Sets the soft switches for 40-column text mode, via SETTXT ($FB39).
void a2_settxt();
// Sets the soft switches for mixed lo-res graphics mode and clears the
// graphics area, via SETGR ($FB40).
void a2_setgr();

// ---------------------------------------------------------------------------
// I/O hooks (IN#/PR#).

// Points the character-input hook ($38/$39) at the ROM keyboard routine, via
// SETKBD ($FE89), or at slot `slot`'s firmware ($Cn00), via INPORT ($FE8B).
void a2_setkbd();
void a2_inport(unsigned char slot);
// Points the character-output hook ($36/$37) at the ROM screen routine, via
// SETVID ($FE93), or at slot `slot`'s firmware ($Cn00), via OUTPORT ($FE95).
void a2_setvid();
void a2_outport(unsigned char slot);

// ---------------------------------------------------------------------------
// Memory, cassette and the Monitor.

// Copies the inclusive byte range [from, to] to `dest`, via MOVE ($FE2C):
// A1 ($3C/$3D) = from, A2 ($3E/$3F) = to, A4 ($42/$43) = dest, Y = 0.
void a2_move(int from, int to, int dest);
// Compares [from, to] with the range starting at `dest`, printing every
// mismatch, via VFY ($FE36). Same staging as a2_move().
void a2_verify(int from, int to, int dest);
// Writes [from, to] to the cassette port, via WRITE ($FECD): A1 = from,
// A2 = to. Not available on machines without a cassette port (IIc, IIgs).
void a2_cassette_write(int from, int to);
// Reads cassette data into [from, to], via READ ($FEFD); prints "ERR" on a
// checksum mismatch.
void a2_cassette_read(int from, int to);
// Enters the Monitor's command loop with the "*" prompt, via MONZ ($FF69).
void a2_monitor();

// ---------------------------------------------------------------------------
// Keyboard, game port, speaker and annunciators (soft switches).

// The keyboard data register (KBD, $C000): bit 7 set means a key is waiting
// and the low 7 bits are its code. Reading it doesn't consume the key.
unsigned char a2_kbd();
// Non-zero when a key is waiting (bit 7 of KBD).
unsigned char a2_kbhit();
// Clears the keyboard strobe (KBDSTRB, $C010), consuming the waiting key.
void a2_kbd_strobe();
// Non-zero while push button `n` (0-2; $C061-$C063, bit 7) is pressed.
unsigned char a2_button(unsigned char n);
// Reads game-port paddle `n` (0-3), 0-255, via PREAD ($FB1E): X = n on
// entry, result in Y.
unsigned char a2_pread(unsigned char n);
// Turns annunciator output `n` (0-3) on or off ($C058 + 2n + on).
void a2_annunciator(unsigned char n, unsigned char on);
// Toggles the speaker once by reading SPKR ($C030).
void a2_click();
// Clicks the speaker `cycles` times, pausing roughly a2_wait(halfPeriod)
// between clicks, to approximate a square-wave tone. Lower `halfPeriod`
// values click faster; there's no exact cycle timing to promise a frequency.
void a2_tone(unsigned char cycles, unsigned char halfPeriod);
// Busy-waits via WAIT ($FCA8): about (26 + 27n + 5n^2) / 2 microseconds.
void a2_wait(unsigned char n);

// ---------------------------------------------------------------------------
// Display soft switches. Reading each switch flips it; no ROM call.

void a2_sw_graphics();    // TXTCLR $C050: show graphics
void a2_sw_text();        // TXTSET $C051: show text
void a2_sw_fullscreen();  // MIXCLR $C052: graphics on the whole screen
void a2_sw_mixed();       // MIXSET $C053: four lines of text at the bottom
void a2_sw_page1();       // TXTPAGE1 $C054: display page 1
void a2_sw_page2();       // TXTPAGE2 $C055: display page 2
void a2_sw_lores();       // LORES $C056: lo-res graphics
void a2_sw_hires();       // HIRES $C057: hi-res graphics

// ---------------------------------------------------------------------------
// Lo-res graphics (40x48), via the Monitor ROM. Call a2_setgr() first.

// Clears the whole lo-res screen / the part above the text window to black,
// via CLRSCR ($F832) / CLRTOP ($F836).
void a2_grclrscr();
void a2_clrtop();
// Sets the lo-res color (0-15) PLOT/HLINE/VLINE use, via SETCOL ($F864),
// which stores it in both nibbles of COLOR ($30).
void a2_color(unsigned char c);
// Adds 3 to the current lo-res color, via NEXTCOL ($F85F).
void a2_nextcol();
// Plots one block at column `x` (0-39), row `y` (0-47), via PLOT ($F800):
// A = y, Y = x.
void a2_plot(unsigned char x, unsigned char y);
// Draws a horizontal line from column `x1` to `x2` (inclusive) on row `y`,
// via HLINE ($F819): A = y, Y = x1, H2 ($2C) = x2. $2C/$2D lie inside
// M6502Codegen.h's scratch range, which is safe because that scratch never
// holds a live value across a call.
void a2_hline(unsigned char x1, unsigned char x2, unsigned char y);
// Draws a vertical line from row `y1` to `y2` (inclusive) in column `x`,
// via VLINE ($F828): A = y1, Y = x, V2 ($2D) = y2.
void a2_vline(unsigned char x, unsigned char y1, unsigned char y2);
// The lo-res color (0-15) at column `x`, row `y`, via SCRN ($F871).
unsigned char a2_scrn(unsigned char x, unsigned char y);

// ---------------------------------------------------------------------------
// Hi-res graphics (280x192), via the Applesoft ROM (Apple ][+ and later).

// Shows hi-res page 1 in mixed mode and clears it, via HGR ($F3E2); sets
// HGR_PAGE ($E6) to $20.
void a2_hgr();
// Shows hi-res page 2 full-screen and clears it, via HGR2 ($F3D8); sets
// HGR_PAGE to $40.
void a2_hgr2();
// Clears the current hi-res page to black, via $F3F2 (CALL 62450).
void a2_hclr();
// Fills the current hi-res page with the color last plotted, via BKGND
// ($F3F6, CALL 62454).
void a2_hbkgnd();
// Sets the hi-res color (0-7, as Applesoft's HCOLOR=) by storing that
// color's bit pattern from Applesoft's color table ($00,$2A,$55,$7F,$80,
// $AA,$D5,$FF) into HGR_COLOR ($E4).
void a2_hcolor(unsigned char c);
// Moves the hi-res cursor to column `x` (0-279), row `y` (0-191) without
// plotting, via HPOSN ($F411): A = y, X = x low byte, Y = x high byte.
void a2_hposn(int x, unsigned char y);
// Plots one dot at column `x`, row `y`, via HPLOT0 ($F457): same registers
// as a2_hposn().
void a2_hplot(int x, unsigned char y);
// Draws a line from the last plotted point to column `x`, row `y`, via HGLIN
// ($F53A): A = x low byte, X = x high byte, Y = y.
void a2_hlineto(int x, unsigned char y);
// Sets the shape scale factor (HGR_SCALE, $E7) for a2_draw()/a2_xdraw().
void a2_hscale(unsigned char scale);
// Draws / XOR-draws the shape whose definition starts at `shape` at the
// hi-res cursor, with rotation `rot` (0-63), via DRAW0 ($F601) / XDRAW0
// ($F65D): X = shape low byte, Y = shape high byte, A = rot.
void a2_draw(int shape, unsigned char rot);
void a2_xdraw(int shape, unsigned char rot);

#endif
