#ifndef RCC_RT_COCO_H
#define RCC_RT_COCO_H

// TRS-80 Color Computer (CoCo 1/2) runtime for rcc's 6809 backend (--target=6809), in four
// objects: coco.lib (the 32x16 text screen and its 64x32 semigraphics), coco_input.lib
// (keyboard matrix, joysticks and fire buttons), coco_sound.lib (the 6-bit DAC) and
// coco_video.lib (VDG/SAM display modes and bitmap graphics). Each object
// stands alone; none calls into another.
//
// Every function reaches the hardware through a fixed memory-mapped address rather than a ROM
// call: video RAM, PIA0 ($FF00-$FF03), PIA1 ($FF20-$FF23) and the SAM's set/clear register
// pairs ($FFC0-$FFDF).
//
// A program built with this library is loaded by Color BASIC (LOADM/CLOADM, then EXEC) at
// $3000, and runs alongside the BASIC ROM rather than replacing it: the 60Hz IRQ Color BASIC
// enabled keeps running through its RAM vector, and the PIAs keep the data directions BASIC
// gave them (PIA0 port A input and port B output; PIA1 port A bits 7-1 and port B bits 7-3
// output). Code, globals and the compiler's scratch cells all sit in the program image at $3000
// and up, and the stack starts at $7F00, so nothing collides with BASIC's direct page and
// workspace ($0000-$03FF), text screen ($0400-$05FF), Disk BASIC's buffers ($0600-$0DFF) or
// Extended BASIC's graphics pages; the machine needs 32K of RAM.
//
// Text screen: video RAM at $0400-$05FF (1024-1535), 32 columns by 16 rows with no
// interleaving, the VDG's alphanumeric mode. A cell's byte is a VDG character code, not ASCII:
// bit 7 selects a semigraphics-4 block instead of a character, and for a character bit 6 is
// wired to the VDG's INV input, so codes $40-$7F show dark characters on the green screen
// Color BASIC uses and $00-$3F show the same 64 characters inverted. coco_putc() and the
// functions built on it show ASCII 32-95 (uppercase letters, digits, punctuation, space) as
// (c & 63) | 64, the normal-video code. The VDG has no lowercase glyphs, so ASCII 96-127
// (lowercase letters and ` { | } ~ DEL) are shown the way Color BASIC shows lowercase: as the
// inverse-video character 32 codes lower (c & 31). Bit 7 of `c` is ignored. coco_putraw()
// stores any code unchanged.
//
// The keyboard is a 7x8 switch matrix read by polling: a column is selected by driving its
// PIA0 port B bit low ($FF02), and pressed keys in that column pull their row bits of PIA0 port
// A ($FF00, bits 0-6) low. Rows and columns:
//         col 0   1   2   3     4     5     6      7
//   row 0     @   A   B   C     D     E     F      G
//   row 1     H   I   J   K     L     M     N      O
//   row 2     P   Q   R   S     T     U     V      W
//   row 3     X   Y   Z   UP    DOWN  LEFT  RIGHT  SPACE
//   row 4     0   1   2   3     4     5     6      7
//   row 5     8   9   :   ;     ,     -     .      /
//   row 6     ENTER CLEAR BREAK -   -     -     -      SHIFT
//
// The joysticks and the DAC share one analog multiplexer, selected by PIA0's CA2 (SEL1, $FF01
// bit 3) and CB2 (SEL2, $FF03 bit 3); with both low it routes the DAC to the TV sound, and
// PIA1's CB2 ($FF23 bit 3) enables that sound output. A joystick axis is read by successive
// approximation against the DAC ($FF20 bits 7-2) through the comparator on PIA0 port A bit 7.
//
// Not covered: the cassette port and the RS-232 bit-banger (both need cycle-exact timing loops
// the compiler doesn't guarantee), the floppy controller (Disk BASIC's DSKCON or NMI-driven
// transfer loops), the 60Hz field-sync interrupt (Color BASIC's IRQ handler already owns it and
// acknowledges it before a program could poll it), the single-bit sound output on $FF22 bit 1,
// and CoCo 3 GIME features.

#define COCO_VIDEO_BASE 1024u
#define COCO_COLS 32
#define COCO_ROWS 16

#define COCO_PIA0_DA 65280u
#define COCO_PIA0_CRA 65281u
#define COCO_PIA0_DB 65282u
#define COCO_PIA0_CRB 65283u
#define COCO_PIA1_DA 65312u
#define COCO_PIA1_CRA 65313u
#define COCO_PIA1_DB 65314u
#define COCO_PIA1_CRB 65315u
#define COCO_SAM_BASE 65472u

// --- coco.lib: text screen ---------------------------------------------------------------------

// Fills the whole screen with spaces and homes the cursor (row 0, column 0) that
// coco_putchar()/coco_print()/coco_newline() track.
void coco_cls();
// Writes one character at (row, col), both 0-based, encoded as this file's header describes; no
// bounds checking. Doesn't move the coco_putchar() cursor.
void coco_putc(int row, int col, unsigned char c);
// Stores a raw VDG code at (row, col): $00-$3F inverse character, $40-$7F normal character,
// $80-$FF semigraphics-4 block. No bounds checking.
void coco_putraw(int row, int col, unsigned char code);
// Returns the raw VDG code at (row, col).
unsigned char coco_getraw(int row, int col);
// Writes a NUL-terminated string left to right starting at (row, col), via coco_putc(); does
// not wrap or clip, and doesn't move the coco_putchar() cursor.
void coco_puts(int row, int col, char *s);

// Moves coco_putchar()'s cursor to (row, col), both 0-based; no bounds checking.
void coco_gotoxy(int row, int col);
// Scrolls the whole screen up one row and fills the bottom row with spaces. Doesn't move the
// cursor.
void coco_scroll();
// Moves the cursor to column 0 of the next row, scrolling first if it was on the bottom row.
void coco_newline();
// Writes one character at the cursor and advances it, wrapping and scrolling at the edges; '\n'
// calls coco_newline() instead.
void coco_putchar(unsigned char c);
// Writes a NUL-terminated string via coco_putchar().
void coco_print(char *s);

// Semigraphics on the text screen, the same 64x32 grid as Color BASIC's SET/RESET/POINT: each
// cell holds 2x2 elements (bit 3 top-left, bit 2 top-right, bit 1 bottom-left, bit 0
// bottom-right) sharing one color in bits 6-4. Colors are 1-8: green, yellow, blue, red, buff,
// cyan, magenta, orange.
//
// Lights element (x, y), x 0-63 and y 0-31, and sets its cell's color to `color` (1-8). A cell
// that held a character becomes an empty black block first.
void coco_set(int x, int y, int color);
// Turns element (x, y) off. A cell that held a character becomes an empty black block.
void coco_reset(int x, int y);
// Returns -1 if element (x, y)'s cell holds a character, 0 if the element is off, otherwise its
// cell's color (1-8).
int coco_point(int x, int y);

// --- coco_input.lib: keyboard, joysticks, fire buttons -----------------------------------------

#define COCO_KEY_BREAK 3
#define COCO_KEY_LEFT 8
#define COCO_KEY_RIGHT 9
#define COCO_KEY_DOWN 10
#define COCO_KEY_CLEAR 12
#define COCO_KEY_ENTER 13
#define COCO_KEY_UP 94

// Strobes keyboard column `col` (0-7) and returns its row bits, 1 for each key held: bit n is
// row n (0-6). A row that already reads low with no column selected (a held fire button pulls
// row 0 or 1 low) is reported as 0. Leaves every column deselected afterwards.
unsigned char coco_kbd_column(int col);
// Returns 1 if the key at matrix (row, col) is held, otherwise 0.
int coco_key_down(int row, int col);
// Returns 1 if any key other than SHIFT is held, otherwise 0.
int coco_any_key();
// Returns the code of the first held key in matrix order (column 0-7, then row 0-6), or 0 when
// none is held; doesn't wait. Letters are uppercase ASCII; ENTER, CLEAR, BREAK and the arrows
// return the COCO_KEY_* codes Color BASIC uses. With SHIFT held, digits and punctuation give
// their shifted keycap symbols (SHIFT+1 '!', ... SHIFT+9 ')', ':' '*', ';' '+', ',' '<', '-' '=',
// '.' '>', '/' '?'); SHIFT doesn't change any other key.
int coco_inkey();
// Waits until a key is pressed, then until every key is released, and returns the
// coco_inkey() code it saw.
int coco_getkey();
// Reads joystick axis `axis` as 0-63, numbered as Color BASIC's JOYSTK: 0 right joystick
// horizontal, 1 right vertical, 2 left horizontal, 3 left vertical. Sound output is disabled
// during the read, and the multiplexer, DAC and sound-enable settings are restored afterwards.
int coco_joystick(int axis);
// Returns 1 if fire button `n` (0 right joystick, 1 left joystick) is held, otherwise 0.
int coco_button(int n);

// --- coco_sound.lib: the 6-bit DAC -------------------------------------------------------------

// Routes the DAC to the TV sound (multiplexer SEL1 = SEL2 = 0) and enables sound output.
void coco_sound_on();
// Disables sound output.
void coco_sound_off();
// Sets the DAC to `level` (0-63, masked), keeping the RS-232 output bit at its idle mark level.
void coco_dac(int level);
// Plays a square wave on the DAC between 0 and `volume` (0-63): `cycles` periods, each half
// period `half_period` iterations of a delay loop. Pitch therefore depends on code speed, not a
// fixed unit of time. Turns sound on first and leaves it on.
void coco_tone(int half_period, int cycles, int volume);

// --- coco_video.lib: display modes, bitmap graphics --------------------------------------------

// Display modes for coco_video_mode(): VDG mode and SAM mode together, as width x height x
// colors. Color BASIC's PMODE 0-4 are COCO_MODE_RG2, CG3, RG3, CG6 and RG6.
#define COCO_MODE_TEXT 0
#define COCO_MODE_CG1 1
#define COCO_MODE_RG1 2
#define COCO_MODE_CG2 3
#define COCO_MODE_RG2 4
#define COCO_MODE_CG3 5
#define COCO_MODE_RG3 6
#define COCO_MODE_CG6 7
#define COCO_MODE_RG6 8

// A graphics page that Color BASIC and Disk BASIC leave alone (Disk Extended BASIC's own
// PCLEAR area), large enough for any mode.
#define COCO_GFX_PAGE 3584u

// Selects display mode `mode` (COCO_MODE_*), setting the VDG's A/G and GM2-GM0 bits on PIA1
// port B ($FF22 bits 7-4, keeping bits 2-0) and the SAM's V2-V0, plus the color set `css` (0 or
// 1, $FF22 bit 3). Text mode with css 0 is green, css 1 orange; in graphics modes css picks
// green/yellow/blue/red or buff/cyan/magenta/orange (4-color) and green or buff (2-color). An
// unknown mode is ignored. Doesn't move the display start - see coco_video_base().
void coco_video_mode(int mode, int css);
// Sets the display start address (the SAM's F6-F0 offset, in 512-byte units, so `addr` is
// rounded down to a multiple of 512) used by the VDG and by coco_gfx_*(). The text screen is at
// COCO_VIDEO_BASE.
void coco_video_base(unsigned addr);
// Returns the current mode, as last given to coco_video_mode() (COCO_MODE_TEXT at start-up).
int coco_get_mode();
// Returns the current mode's width and height in pixels (32 and 16 for text).
int coco_gfx_width();
int coco_gfx_height();
// Fills the current graphics page with `color` (0-1 in 2-color modes, 0-3 in 4-color modes).
// Does nothing in text mode.
void coco_gfx_cls(int color);
// Sets pixel (x, y) of the current graphics page to `color`; coordinates outside the current
// mode and text mode are ignored.
void coco_gfx_pset(int x, int y, int color);
// Returns pixel (x, y)'s color, or -1 for coordinates outside the current mode or text mode.
int coco_gfx_point(int x, int y);

#endif
