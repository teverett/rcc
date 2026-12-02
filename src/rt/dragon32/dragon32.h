#ifndef RCC_RT_DRAGON32_H
#define RCC_RT_DRAGON32_H

// Dragon 32 (Dragon Data Ltd) runtime for rcc's 6809 backend (--target=6809), in five objects:
// dragon32.lib (the 32x16 text screen and its 64x32 semigraphics), dragon32_input.lib (keyboard
// matrix, joysticks and fire buttons), dragon32_sound.lib (the 6-bit DAC), dragon32_video.lib
// (VDG/SAM display modes and bitmap graphics) and dragon32_io.lib (printer port, cassette and
// the BASIC TIMER count). Each object stands alone; none calls into another.
//
// The hardware is reached through fixed memory-mapped addresses: video RAM, PIA0
// ($FF00-$FF03), PIA1 ($FF20-$FF23) and the SAM's set/clear register pairs ($FFC0-$FFDF). The
// cassette block transfers call the BASIC ROM through its documented vector table at
// $A004-$A00D.
//
// A program built with this library is loaded by BASIC (CLOADM or LOADM, then EXEC) at $3000
// and runs alongside the BASIC ROM: the 50Hz field-sync IRQ keeps running through BASIC's
// handler, which counts the TIMER value, and the PIAs keep the data directions BASIC gave them
// (PIA0 port A input and port B output; PIA1 port A bits 7-1 and port B bits 7-3 output). Code,
// globals and the compiler's scratch cells sit in the image at $3000 and up and the stack
// starts at $7F00, clear of BASIC's workspace ($0000-$03FF), the text screen ($0400-$05FF) and
// DragonDOS's workspace ($0600-$0BFF); the machine needs 32K of RAM.
//
// Text screen: video RAM at $0400-$05FF (1024-1535), 32 columns by 16 rows, the VDG's
// alphanumeric mode. A cell's byte is a VDG character code, not ASCII: bit 7 selects a
// semigraphics-4 block instead of a character, and for a character bit 6 selects normal
// video, so codes $40-$7F show dark characters on the green screen BASIC uses and $00-$3F show
// the same 64 characters inverted. dragon32_putc() and the functions built on it show ASCII
// 32-95 (uppercase letters, digits, punctuation, space) as (c & 63) | 64. The VDG has no
// lowercase glyphs, so ASCII 96-127 are shown the way BASIC shows lowercase: as the inverse
// character 32 codes lower (c & 31). Bit 7 of `c` is ignored. dragon32_putraw() stores any
// code unchanged.
//
// The keyboard is a 7x8 switch matrix read by polling: a column is selected by driving its
// PIA0 port B bit low ($FF02), and pressed keys in that column pull their row bits of PIA0 port
// A ($FF00, bits 0-6) low. Rows and columns:
//         col 0     1     2     3     4     5     6      7
//   row 0     0     1     2     3     4     5     6      7
//   row 1     8     9     :     ;     ,     -     .      /
//   row 2     @     A     B     C     D     E     F      G
//   row 3     H     I     J     K     L     M     N      O
//   row 4     P     Q     R     S     T     U     V      W
//   row 5     X     Y     Z     UP    DOWN  LEFT  RIGHT  SPACE
//   row 6     ENTER CLEAR BREAK -     -     -     -      SHIFT
//
// The joysticks and the DAC share one analog multiplexer, selected by PIA0's CA2 ($FF01 bit 3,
// least significant select bit) and CB2 ($FF03 bit 3, most significant); with both low it
// routes the DAC to the TV sound, and PIA1's CB2 ($FF23 bit 3) enables that sound output. A
// joystick axis is read by successive approximation against the DAC ($FF20 bits 7-2) through
// the comparator on PIA0 port A bit 7.
//
// PIA1 port A bit 1 is the printer strobe, through an inverting buffer: 0 leaves the strobe
// line high (idle). Every write to $FF20 here keeps that bit as it was.
//
// Not covered: the single-bit sound output ($FF22 bit 1, an input as BASIC leaves PIA1's data
// direction), bit-level cassette I/O (cycle-timed; the ROM's block routines are used instead),
// the printer acknowledge line (PIA1 CA1, unused by the Dragon's own software), the cartridge
// FIRQ, and the field-sync interrupt itself (owned by BASIC's IRQ handler).

#define DRAGON32_VIDEO_BASE 1024u
#define DRAGON32_COLS 32
#define DRAGON32_ROWS 16

#define DRAGON32_PIA0_DA 65280u
#define DRAGON32_PIA0_CRA 65281u
#define DRAGON32_PIA0_DB 65282u
#define DRAGON32_PIA0_CRB 65283u
#define DRAGON32_PIA1_DA 65312u
#define DRAGON32_PIA1_CRA 65313u
#define DRAGON32_PIA1_DB 65314u
#define DRAGON32_PIA1_CRB 65315u
#define DRAGON32_SAM_BASE 65472u

// --- dragon32.lib: text screen -----------------------------------------------------------------

// Fills the whole screen with spaces and homes the cursor (row 0, column 0) that
// dragon32_putchar()/dragon32_print()/dragon32_newline() track.
void dragon32_cls();
// Writes one character at (row, col), both 0-based, encoded as this file's header describes; no
// bounds checking. Doesn't move the dragon32_putchar() cursor.
void dragon32_putc(int row, int col, unsigned char c);
// Stores a raw VDG code at (row, col): $00-$3F inverse character, $40-$7F normal character,
// $80-$FF semigraphics-4 block. No bounds checking.
void dragon32_putraw(int row, int col, unsigned char code);
// Returns the raw VDG code at (row, col).
unsigned char dragon32_getraw(int row, int col);
// Writes a NUL-terminated string left to right starting at (row, col), via dragon32_putc();
// does not wrap or clip, and doesn't move the dragon32_putchar() cursor.
void dragon32_puts(int row, int col, char *s);

// Moves dragon32_putchar()'s cursor to (row, col), both 0-based; no bounds checking.
void dragon32_gotoxy(int row, int col);
// Scrolls the whole screen up one row and fills the bottom row with spaces. Doesn't move the
// cursor.
void dragon32_scroll();
// Moves the cursor to column 0 of the next row, scrolling first if it was on the bottom row.
void dragon32_newline();
// Writes one character at the cursor and advances it, wrapping and scrolling at the edges; '\n'
// calls dragon32_newline() instead.
void dragon32_putchar(unsigned char c);
// Writes a NUL-terminated string via dragon32_putchar().
void dragon32_print(char *s);

// Semigraphics on the text screen, the same 64x32 grid as BASIC's SET/RESET/POINT: each cell
// holds 2x2 elements (bit 3 top-left, bit 2 top-right, bit 1 bottom-left, bit 0 bottom-right)
// sharing one color in bits 6-4. Colors are 1-8: green, yellow, blue, red, buff, cyan, magenta,
// orange.
//
// Lights element (x, y), x 0-63 and y 0-31, and sets its cell's color to `color` (1-8). A cell
// that held a character becomes an empty black block first.
void dragon32_set(int x, int y, int color);
// Turns element (x, y) off. A cell that held a character becomes an empty black block.
void dragon32_reset(int x, int y);
// Returns -1 if element (x, y)'s cell holds a character, 0 if the element is off, otherwise its
// cell's color (1-8).
int dragon32_point(int x, int y);

// --- dragon32_input.lib: keyboard, joysticks, fire buttons -------------------------------------

#define DRAGON32_KEY_BREAK 3
#define DRAGON32_KEY_LEFT 8
#define DRAGON32_KEY_RIGHT 9
#define DRAGON32_KEY_DOWN 10
#define DRAGON32_KEY_CLEAR 12
#define DRAGON32_KEY_ENTER 13
#define DRAGON32_KEY_UP 94

// Strobes keyboard column `col` (0-7) and returns its row bits, 1 for each key held: bit n is
// row n (0-6). A row that already reads low with no column selected (a held fire button pulls
// row 0 or 1 low) is reported as 0. Leaves every column deselected afterwards.
unsigned char dragon32_kbd_column(int col);
// Returns 1 if the key at matrix (row, col) is held, otherwise 0.
int dragon32_key_down(int row, int col);
// Returns 1 if any key other than SHIFT is held, otherwise 0.
int dragon32_any_key();
// Returns the code of the first held key in matrix order (column 0-7, then row 0-6), or 0 when
// none is held; doesn't wait. Letters are uppercase ASCII; ENTER, CLEAR, BREAK and the arrows
// return the DRAGON32_KEY_* codes BASIC uses. With SHIFT held, digits and punctuation give
// their shifted keycap symbols (SHIFT+1 '!', ... SHIFT+9 ')', ':' '*', ';' '+', ',' '<', '-' '=',
// '.' '>', '/' '?'); SHIFT doesn't change any other key.
int dragon32_inkey();
// Waits until a key is pressed, then until every key is released, and returns the
// dragon32_inkey() code it saw.
int dragon32_getkey();
// Reads analog multiplexer input `axis` (0-3) as 0-63; BASIC's JOYSTK numbers them 0 right
// joystick horizontal, 1 right vertical, 2 left horizontal, 3 left vertical. Sound output is
// disabled during the read, and the multiplexer, DAC and sound-enable settings are restored
// afterwards.
int dragon32_joystick(int axis);
// Returns 1 if the fire button on PIA0 port A bit `n` (0 or 1) is held, otherwise 0.
int dragon32_button(int n);

// --- dragon32_sound.lib: the 6-bit DAC ---------------------------------------------------------

// Routes the DAC to the TV sound (multiplexer select lines both 0) and enables sound output.
void dragon32_sound_on();
// Disables sound output.
void dragon32_sound_off();
// Sets the DAC to `level` (0-63, masked), leaving the printer strobe bit as it was.
void dragon32_dac(int level);
// Plays a square wave on the DAC between 0 and `volume` (0-63): `cycles` periods, each half
// period `half_period` iterations of a delay loop. Pitch therefore depends on code speed, not a
// fixed unit of time. Turns sound on first and leaves it on.
void dragon32_tone(int half_period, int cycles, int volume);

// --- dragon32_video.lib: display modes, bitmap graphics ----------------------------------------

// Display modes for dragon32_video_mode(): VDG mode and SAM mode together, as width x height x
// colors. BASIC's PMODE 0-4 are DRAGON32_MODE_RG2, CG3, RG3, CG6 and RG6.
#define DRAGON32_MODE_TEXT 0
#define DRAGON32_MODE_CG1 1
#define DRAGON32_MODE_RG1 2
#define DRAGON32_MODE_CG2 3
#define DRAGON32_MODE_RG2 4
#define DRAGON32_MODE_CG3 5
#define DRAGON32_MODE_RG3 6
#define DRAGON32_MODE_CG6 7
#define DRAGON32_MODE_RG6 8

// A 512-byte-aligned graphics page large enough for any mode: DragonDOS's first graphics page
// ($0C00-$23FF). Without DragonDOS, BASIC's graphics pages start at $0600 instead, and a 6K mode
// here also covers the first 1.5K of BASIC's program area.
#define DRAGON32_GFX_PAGE 3072u

// Selects display mode `mode` (DRAGON32_MODE_*), setting the VDG's A/G and GM2-GM0 bits on
// PIA1 port B ($FF22 bits 7-4, keeping bits 2-0) and the SAM's V2-V0, plus the color set `css`
// (0 or 1, $FF22 bit 3). Text mode with css 0 is green, css 1 orange; in graphics modes css
// picks green/yellow/blue/red or buff/cyan/magenta/orange (4-color) and green or buff
// (2-color). An unknown mode is ignored. Doesn't move the display start - see
// dragon32_video_base().
void dragon32_video_mode(int mode, int css);
// Sets the display start address (the SAM's F6-F0 offset, in 512-byte units, so `addr` is
// rounded down to a multiple of 512) used by the VDG and by dragon32_gfx_*(). The text screen
// is at DRAGON32_VIDEO_BASE.
void dragon32_video_base(unsigned addr);
// Returns the current mode, as last given to dragon32_video_mode() (DRAGON32_MODE_TEXT at
// start-up).
int dragon32_get_mode();
// Returns the current mode's width and height in pixels (32 and 16 for text).
int dragon32_gfx_width();
int dragon32_gfx_height();
// Fills the current graphics page with `color` (0-1 in 2-color modes, 0-3 in 4-color modes).
// Does nothing in text mode.
void dragon32_gfx_cls(int color);
// Sets pixel (x, y) of the current graphics page to `color`; coordinates outside the current
// mode and text mode are ignored.
void dragon32_gfx_pset(int x, int y, int color);
// Returns pixel (x, y)'s color, or -1 for coordinates outside the current mode or text mode.
int dragon32_gfx_point(int x, int y);

// --- dragon32_io.lib: printer, cassette, timer -------------------------------------------------

// Returns 1 while the printer's busy line (PIA1 port B bit 0) is high, otherwise 0.
int dragon32_printer_busy();
// Waits until the printer isn't busy, puts `c` on the printer data lines (PIA0 port B, shared
// with the keyboard columns) and pulses the strobe; sends `c` unchanged, with no line-ending
// translation. Leaves every keyboard column deselected afterwards.
void dragon32_printer_putc(unsigned char c);
// Sends a NUL-terminated string via dragon32_printer_putc().
void dragon32_printer_print(char *s);

// Turns the cassette motor relay (PIA1 CA2) on or off.
void dragon32_motor_on();
void dragon32_motor_off();

// Cassette block types, as BASIC writes them.
#define DRAGON32_BLOCK_HEADER 0
#define DRAGON32_BLOCK_DATA 1
#define DRAGON32_BLOCK_EOF 255

// The ROM's block routines mask IRQ and FIRQ and leave them masked; dragon32_cas_stop()
// restores the masks the last dragon32_cas_*_start() found.
//
// Turns the motor on and writes the leader that must precede the first block (the ROM's
// WRLDR).
void dragon32_cas_write_start();
// Writes one block of `len` bytes (0-255) of type `type` from `buf` (the ROM's WRBLK).
void dragon32_cas_write_block(int type, unsigned char *buf, int len);
// Turns the motor on and synchronises with the tape (the ROM's CASSON).
void dragon32_cas_read_start();
// Reads the next block into `buf` (which needs room for 255 bytes) with the ROM's RDBLK.
// Returns 0 on success, 1 for a checksum error or 2 if the data didn't read back from memory.
int dragon32_cas_read_block(unsigned char *buf);
// The type and length of the block last read by dragon32_cas_read_block().
int dragon32_cas_block_type();
int dragon32_cas_block_length();
// Turns the motor off and restores the condition codes the last dragon32_cas_*_start() found.
void dragon32_cas_stop();

// BASIC's TIMER count ($0112-$0113), advanced by BASIC's IRQ handler once per 50Hz field.
unsigned dragon32_timer();
void dragon32_set_timer(unsigned value);

#endif
