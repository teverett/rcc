#ifndef RCC_RT_TRS80_H
#define RCC_RT_TRS80_H

// TRS-80 Model I/III runtime for rcc's Z80 backend (--target=z80).
//
// Every function here reaches real TRS-80 hardware directly - video RAM and the keyboard matrix
// through fixed memory-mapped addresses, the cassette output latch through I/O port $FF - rather
// than through a ROM call. Model I and Model III ROMs put the same logical routine (CLS,
// keyboard-to-ASCII, ...) at different entry points, while the hardware below is the same on both
// machines.
//
// Video RAM ($3C00-$3FFF) is a plain 64-column by 16-row grid with no row interleaving.
// Printable ASCII ($20-$5A) matches the character generator's own codes on both machines. A
// byte with bit 7 set and bit 6 clear is a 2x3 block-graphics cell: bits 0/1 light the
// top-left/top-right block, bits 2/3 the middle pair and bits 4/5 the bottom pair (Model I: the
// Z8 74LS153 graphics multiplexer in the TRS-80 Micro Computer Technical Reference Handbook
// schematic; Model III: Technical Reference Manual, video section, "VD7 is a one and VD6 is a
// zero"). That gives a 128x48 pixel grid.
//
// The keyboard matrix ($3800-$38FF) is read one row at a time: address $3800 | (1 << row) returns
// a mask with bit `col` set while that key is held. The layout is identical on Model I and Model
// III (Model I Technical Reference Handbook keyboard schematic; Model III Technical Reference
// Manual, Figure 10):
//
//   row 0  @ A B C D E F G           row 4  0 1 2 3 4 5 6 7
//   row 1  H I J K L M N O           row 5  8 9 : ; , - . /
//   row 2  P Q R S T U V W           row 6  ENTER CLEAR BREAK UP DOWN LEFT RIGHT SPACE
//   row 3  X Y Z                     row 7  SHIFT (bit 0), Model III right SHIFT (bit 1)
//
// On a Model I both SHIFT keys are wired to row 7 bit 0; the Model III moves the right one to
// bit 1.

#define TRS80_VIDEO_BASE 15360u
#define TRS80_COLS 64
#define TRS80_ROWS 16
#define TRS80_KEYBOARD_BASE 14336u
#define TRS80_PIXEL_COLS 128
#define TRS80_PIXEL_ROWS 48

// Codes trs80_key_ascii() returns for the keys that have no printable keycap. BREAK, the
// arrows except UP, ENTER and CLEAR use the control codes Level II BASIC Reference Manual
// Appendix C lists for those keys (BREAK, BKSP, HT, LF, CR, EREOF); UP uses the code of the
// up-arrow character in the same appendix.
#define TRS80_KEY_BREAK 1
#define TRS80_KEY_LEFT 8
#define TRS80_KEY_RIGHT 9
#define TRS80_KEY_DOWN 10
#define TRS80_KEY_ENTER 13
#define TRS80_KEY_CLEAR 31
#define TRS80_KEY_UP 91

// Fills the whole screen with spaces and homes the cursor (row 0, column 0) that
// trs80_putchar()/trs80_print()/trs80_newline() track.
void trs80_cls();
// Writes one character at (row, col), both 0-based; no bounds checking. Doesn't touch or move
// the trs80_putchar() cursor.
void trs80_putc(int row, int col, unsigned char c);
// Writes a NUL-terminated string left to right starting at (row, col), via trs80_putc(); does
// not wrap or clip at the screen's own edges, and doesn't touch or move the trs80_putchar()
// cursor.
void trs80_puts(int row, int col, char *s);

// Moves trs80_putchar()'s own cursor to (row, col), both 0-based; no bounds checking.
void trs80_gotoxy(int row, int col);
// Scrolls the whole screen up by one row (row 0's own contents are lost), via trs80_putc(), and
// fills the newly-exposed bottom row with spaces. Doesn't move the cursor.
void trs80_scroll();
// Moves the cursor to column 0 of the next row, scrolling via trs80_scroll() first if the
// cursor was already on the bottom row.
void trs80_newline();
// Writes one character at the cursor and advances it one column, via trs80_putc(); a '\n'
// instead calls trs80_newline() and writes nothing. Wraps to the next row (scrolling if needed,
// via trs80_newline()) once the cursor would otherwise run past the last column.
void trs80_putchar(unsigned char c);
// Writes a NUL-terminated string via trs80_putchar(), one character at a time.
void trs80_print(char *s);

// Reads the keyboard matrix row selected by `row` (0-7, picking address
// TRS80_KEYBOARD_BASE | (1 << row)): bit `col` of the result is set while that row/column's own
// key is held down.
unsigned char trs80_key_row(unsigned char row);
// Returns 1 if any key anywhere in the matrix is held down, 0 otherwise.
unsigned char trs80_any_key_down();
// Returns 1 while either SHIFT key is held down, 0 otherwise.
unsigned char trs80_shift_down();
// Returns the code of the held-down key in the lowest row and column of rows 0-6, or 0 if none
// is held. Printable keys return their keycap's ASCII: the lower legend, or the upper one while
// SHIFT is held (SHIFT+1 is '!', SHIFT+: is '*', SHIFT+- is '='); letters are always upper case,
// and @ and 0, which have no upper legend, return themselves. SPACE is 32 and the other row 6
// keys return the TRS80_KEY_* codes, with or without SHIFT.
unsigned char trs80_key_ascii();
// Waits until trs80_key_ascii() reports a key and returns its code. Does not wait for the key
// to be released.
unsigned char trs80_wait_key();

// Lights (set) or clears (reset) block-graphics pixel (x, y), x 0-127 and y 0-47; no bounds
// checking. A cell that held a text character becomes a graphics cell with only this pixel's
// state taken from the call.
void trs80_set_pixel(int x, int y);
void trs80_reset_pixel(int x, int y);
// Returns 1 if pixel (x, y) is lit, 0 if it is dark or its cell holds a text character.
unsigned char trs80_point(int x, int y);

// Writes `level` (0-3) to the cassette output latch, port $FF bits 0-1, which drives the
// cassette AUX output; toggling it is the only one-bit sound output either machine has. Bits 2-7
// are written as 0: on a Model I that also turns the cassette motor relay off (bit 2) and
// selects 64-column video (bit 3); on a Model III those bits are unused.
void trs80_cassette_out(unsigned char level);

#endif
