#ifndef RCC_RT_ORIC_H
#define RCC_RT_ORIC_H

// Tangerine Oric-1 / Oric Atmos runtime for rcc's 6502 backend (--target=6502).
//
// Both models have the same 6502A CPU, memory map, 6522 VIA, AY-3-8912 sound chip and ULA video,
// so one library serves both. Nothing here calls the ROM: the Oric-1's ROM (v1.0) and the
// Atmos's (v1.1) put their routines at different addresses. Everything is reached through
// hardware that sits at the same address on both models:
//
// - Text screen RAM, $BB80-$BFDF: 40 columns by 28 rows, one byte per cell. Codes 32-126 are
//   ASCII characters; bit 7 shows the cell in inverse colours; codes 0-31 are serial attributes that
//   change ink, paper, character set or video mode from that cell to the end of the row (Oric
//   Atmos manual, chapter 7 and appendices 1-2).
// - HIRES screen, $A000-$BF3F: 240x200 pixels, 40 bytes per row; with bit 6 set a byte's bits
//   5-0 are six pixels, leftmost in bit 5; with bit 6 clear it is a serial attribute. The bottom
//   three text rows ($BF68-$BFDF) stay visible below it. Video attributes 24-31 select the mode:
//   bit 2 set is HIRES, clear is TEXT; bit 1 set is 50 Hz, clear is 60 Hz (Atmos manual,
//   appendix 2 and the HIRES screen map; "Computing with the Oric 1", Newnes, "Advanced
//   graphics", for the pixel bit order). The
//   character sets live in RAM just below the active screen: $B400/$B800 (standard/alternate)
//   in TEXT mode, $9800/$9C00 in HIRES mode (Atmos manual, chapter 7).
// - The 6522 VIA, $0300-$030F (Atmos manual, chapter 11; register layout from the 6522
//   datasheet). The Oric-1 48K schematic (Oric Products International, drawing 8NO130) wires it
//   as follows: port A is the AY-3-8912's data bus and the printer data lines; CA2 drives the
//   AY's BC1 and CB2 its BDIR (BC2 is tied high); PB0-PB2 select the keyboard row; PB3 reads the
//   keyboard sense line; PB4 is the printer strobe; CA1 is the printer acknowledge; PB6 drives
//   the cassette relay; PB7 is the cassette output; CB1 is the cassette input. The AY's I/O
//   port A drives the eight keyboard column lines.
//
// The ROM's interrupt handler scans the keyboard through the same VIA port A and AY register
// 14, so every VIA/AY sequence below runs between `sei` and `cli`: each of those functions
// returns with interrupts enabled. Between calls that handler may rewrite the keyboard row, AY
// register 14 and the AY address latch.
//
// Out of reach without ROM calls: decoding keys to characters (the matrix position of each key
// is fixed by the keyboard PCB, which none of the sources above lists), the cassette data
// format (defined by the ROM's own routines), and the Microdisc/Jasmin disk interfaces.
//
// oric.lib holds the text screen functions, oric_hires.lib the HIRES and character-set
// functions (it needs oric.lib), oric_via.lib the sound, keyboard, printer and cassette
// functions.

#define ORIC_VIDEO_BASE 0xBB80u
#define ORIC_COLS 40
#define ORIC_ROWS 28

#define ORIC_INK_BLACK 0
#define ORIC_INK_RED 1
#define ORIC_INK_GREEN 2
#define ORIC_INK_YELLOW 3
#define ORIC_INK_BLUE 4
#define ORIC_INK_MAGENTA 5
#define ORIC_INK_CYAN 6
#define ORIC_INK_WHITE 7
#define ORIC_ATTR_STANDARD 8
#define ORIC_ATTR_ALTERNATE 9
#define ORIC_ATTR_DOUBLE 10
#define ORIC_ATTR_FLASH 12
#define ORIC_PAPER_BLACK 16
#define ORIC_PAPER_RED 17
#define ORIC_PAPER_GREEN 18
#define ORIC_PAPER_YELLOW 19
#define ORIC_PAPER_BLUE 20
#define ORIC_PAPER_MAGENTA 21
#define ORIC_PAPER_CYAN 22
#define ORIC_PAPER_WHITE 23
#define ORIC_MODE_TEXT_60HZ 24
#define ORIC_MODE_TEXT_50HZ 26
#define ORIC_MODE_HIRES_60HZ 28
#define ORIC_MODE_HIRES_50HZ 30
#define ORIC_INVERSE 128

// Fills the whole text screen with spaces and homes the cursor (row 0, column 0) that
// oric_putchar()/oric_print()/oric_newline() track.
void oric_cls();
// Stores one byte (a character or an attribute) at (row, col), both 0-based; no bounds checking.
// Doesn't move the oric_putchar() cursor.
void oric_putc(int row, int col, unsigned char c);
// Stores a NUL-terminated string left to right from (row, col) through oric_putc(); does not wrap
// or clip, and doesn't move the oric_putchar() cursor.
void oric_puts(int row, int col, char *s);

// Moves oric_putchar()'s cursor to (row, col), both 0-based; no bounds checking.
void oric_gotoxy(int row, int col);
// Scrolls the whole text screen up one row and blanks the bottom row. Doesn't move the cursor.
void oric_scroll();
// Moves the cursor to column 0 of the next row, scrolling first if it is on the bottom row.
void oric_newline();
// Writes one character at the cursor and advances it, wrapping (and scrolling) past the last
// column; '\n' calls oric_newline() instead.
void oric_putchar(unsigned char c);
// Writes a NUL-terminated string through oric_putchar().
void oric_print(char *s);

// HIRES screen (oric_hires.lib).

#define ORIC_HIRES_BASE 0xA000u
#define ORIC_HIRES_WIDTH 240
#define ORIC_HIRES_HEIGHT 200
#define ORIC_HIRES_ROW_BYTES 40
#define ORIC_CHARSET_TEXT 0xB400u
#define ORIC_CHARSET_HIRES 0x9800u
#define ORIC_CHARSET_ALT_OFFSET 0x400u
#define ORIC_CHARSET_BYTES 1920
#define ORIC_MODE_CELL 0xBFDFu

// Copies both character sets from $B400 to $9800, fills the HIRES screen with blank pattern
// bytes (64), then stores ORIC_MODE_HIRES_50HZ at $BFDF, the last cell of the bottom text row,
// which the ULA reads in both modes. Text rows 25-27 keep their contents and stay visible.
// Everything from $9800 up belongs to the screen afterwards.
void oric_hires();
// Copies both character sets back from $9800 to $B400, clears the text screen with oric_cls(),
// then stores ORIC_MODE_TEXT_50HZ at $BFDF.
void oric_text();
// Fills the HIRES screen with blank pattern bytes (64); the bottom three text rows are untouched.
void oric_hires_cls();
// Sets (on != 0) or clears pixel (x, y), x 0-239, y 0-199. Sets bit 6 of the byte it changes, so
// an attribute byte there becomes a pattern byte. No bounds checking.
void oric_pixel(int x, int y, int on);
// Returns 1 if pixel (x, y) is set in a pattern byte, 0 otherwise (including attribute bytes).
int oric_pixel_get(int x, int y);
// Stores a raw byte - a pattern (bit 6 set) or an attribute (0-31) - at byte column col (0-39)
// of HIRES row y.
void oric_hires_put(int col, int y, unsigned char b);
// Replaces the 8-row bitmap of character c in the standard (alt == 0) or alternate set of
// whichever character-set copy the current mode displays; each row's bits 5-0 are its six
// pixels, leftmost in bit 5.
void oric_define_char(int alt, unsigned char c, unsigned char *rows);

// 6522 VIA, AY-3-8912 sound, keyboard, printer and cassette (oric_via.lib).

#define ORIC_VIA_ORB 0x0300u
#define ORIC_VIA_ORA 0x0301u
#define ORIC_VIA_DDRB 0x0302u
#define ORIC_VIA_DDRA 0x0303u
#define ORIC_VIA_PCR 0x030Cu
#define ORIC_VIA_IFR 0x030Du
#define ORIC_VIA_ORA_NH 0x030Fu

#define ORIC_AY_TONE_A_LO 0
#define ORIC_AY_TONE_A_HI 1
#define ORIC_AY_TONE_B_LO 2
#define ORIC_AY_TONE_B_HI 3
#define ORIC_AY_TONE_C_LO 4
#define ORIC_AY_TONE_C_HI 5
#define ORIC_AY_NOISE 6
#define ORIC_AY_MIXER 7
#define ORIC_AY_VOLUME_A 8
#define ORIC_AY_VOLUME_B 9
#define ORIC_AY_VOLUME_C 10
#define ORIC_AY_ENV_LO 11
#define ORIC_AY_ENV_HI 12
#define ORIC_AY_ENV_SHAPE 13
#define ORIC_AY_PORT_A 14
#define ORIC_AY_ENVELOPE 16

// Writes value to AY register reg (0-15): latches the register number, then writes the data,
// through port A with BC1/BDIR on CA2/CB2. Leaves port A as outputs and the AY bus inactive.
void oric_ay_write(unsigned char reg, unsigned char value);
// Reads AY register reg (0-15), switching port A to input for the read and back to output.
unsigned char oric_ay_read(unsigned char reg);

// Sets the 12-bit tone period (0-4095) of channel 0-2 (A-C); the tone is the AY clock / 16 /
// period.
void oric_sound_tone(int channel, unsigned int period);
// Sets the 5-bit noise period (0-31).
void oric_sound_noise(unsigned char period);
// Enables tone on the channels in tone_mask and noise on the channels in noise_mask (bit 0 =
// A, bit 1 = B, bit 2 = C). Keeps the AY's I/O port A an output, which the keyboard needs.
void oric_sound_mixer(unsigned char tone_mask, unsigned char noise_mask);
// Sets channel 0-2's fixed volume (0-15), or ORIC_AY_ENVELOPE to follow the envelope generator.
void oric_sound_volume(int channel, unsigned char level);
// Sets the 16-bit envelope period and the envelope shape (0-15); writing the shape restarts the
// envelope.
void oric_sound_envelope(unsigned int period, unsigned char shape);
// Silences all three channels (volume 0) and disables every tone and noise source.
void oric_sound_off();

// Returns 1 if the key at keyboard row 0-7, column 0-7 is down: selects the row on PB0-PB2,
// drives only that column low through AY register 14, and reads PB3, which reads 1 when a key
// on the row joins a low column to the sense line.
int oric_key_down(int row, int col);
// Returns the columns (bit n = column n) of the keys down on row 0-7.
unsigned char oric_key_row(int row);
// Returns 1 if any key is down, by driving all eight columns low on each row in turn.
int oric_key_any();

// Sends one byte to the Centronics printer port: data on port A, a low pulse on PB4 (STROBE),
// then waits for the acknowledge edge on CA1. Returns 1 when it arrives, 0 if it does not
// within 2000 polls; interrupts stay disabled while it waits. The CA1 edge polarity is whatever
// PCR bit 0 already selects.
int oric_lprint(unsigned char c);

// Closes (on != 0) or opens the cassette motor relay, PB6.
void oric_tape_motor(int on);
// Drives the cassette output line, PB7, high (level != 0) or low.
void oric_tape_out(int level);
// Returns 1 and clears the flag if the cassette input (CB1) has seen an active edge since the
// last call, else 0. The edge polarity is whatever PCR bit 4 already selects.
int oric_tape_in_edge();

#endif
