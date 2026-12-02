#ifndef RCC_RT_DRAGON64_H
#define RCC_RT_DRAGON64_H

// Dragon 64 (Dragon Data Ltd) runtime for rcc's 6809 backend (--target=6809), in six objects:
// dragon64.lib (the 32x16 text screen and its 64x32 semigraphics), dragon64_input.lib (keyboard
// matrix, joysticks and fire buttons), dragon64_sound.lib (the 6-bit DAC), dragon64_video.lib
// (VDG/SAM display modes and bitmap graphics), dragon64_io.lib (printer port, cassette and the
// BASIC TIMER count) and dragon64_serial.lib (the 6551 ACIA serial port). Each object stands
// alone; none calls into another.
//
// The Dragon 64 is a Dragon 32 with 64K of RAM, a second BASIC ROM and a 6551 ACIA. The
// hardware is reached through fixed memory-mapped addresses: video RAM, PIA0 ($FF00-$FF03),
// the ACIA ($FF04-$FF07), PIA1 ($FF20-$FF23) and the SAM's set/clear register pairs
// ($FFC0-$FFDF). The cassette block transfers call BASIC through its indirect jump table.
//
// BASIC runs in one of two modes. The machine starts in 32K mode, laid out as a Dragon 32: SAM
// map type 0, 32K of RAM at $0000-$7FFF and the 32K-mode BASIC ROM at $8000-$BFFF, with the
// indirect jump table at $A000. EXEC with no address (or EXEC 48000) boots 64K mode: SAM map
// type 1, RAM everywhere below $FF00, and the 64K-mode BASIC copied into RAM at $C000-$FEFF,
// with its indirect jump table at $E000. Both modes keep BASIC's direct-page and system
// variables (the cassette parameters at $007C-$007F, TIMER at $0112) where the Dragon 32 has
// them.
//
// PIA1 port B bit 2 ($FF22) is an output on the Dragon 64 that selects the BASIC ROM: 1 the
// 32K-mode ROM (the default), 0 the 64K-mode ROM. Every write to $FF22 here keeps bits 2-0 as
// they were, so the ROM BASIC is running from is never switched out.
//
// A program built with this library is loaded by BASIC (CLOADM or LOADM, then EXEC) at $3000
// and runs alongside BASIC in either mode: the field-sync IRQ (50Hz; 60Hz on the NTSC Tano
// Dragon 64) keeps running through BASIC's handler, which counts the TIMER value, and the PIAs
// keep the data directions BASIC gave them (PIA0 port A input and port B output; PIA1 port A
// bits 7-1 and port B bits 7-2 output). Code, globals and the compiler's scratch cells sit in
// the image at $3000 and up and the stack starts at $7F00, clear of BASIC's workspace
// ($0000-$03FF), the text screen ($0400-$05FF), DragonDOS's workspace ($0600-$0BFF) and, in
// 64K mode, BASIC's RAM copy.
//
// Text screen: video RAM at $0400-$05FF (1024-1535), 32 columns by 16 rows, the VDG's
// alphanumeric mode. A cell's byte is a VDG character code, not ASCII: bit 7 selects a
// semigraphics-4 block instead of a character, and for a character bit 6 selects normal
// video, so codes $40-$7F show dark characters on the green screen BASIC uses and $00-$3F show
// the same 64 characters inverted. dragon64_putc() and the functions built on it show ASCII
// 32-95 (uppercase letters, digits, punctuation, space) as (c & 63) | 64. The VDG has no
// lowercase glyphs, so ASCII 96-127 are shown the way BASIC shows lowercase: as the inverse
// character 32 codes lower (c & 31). Bit 7 of `c` is ignored. dragon64_putraw() stores any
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
// FIRQ, the field-sync interrupt itself (owned by BASIC's IRQ handler), interrupt-driven serial
// I/O (the ACIA's IRQ output shares the CPU's IRQ line with the field sync, and BASIC's handler
// doesn't service it) and switching between 32K and 64K mode.

#define DRAGON64_VIDEO_BASE 1024u
#define DRAGON64_COLS 32
#define DRAGON64_ROWS 16

#define DRAGON64_PIA0_DA 65280u
#define DRAGON64_PIA0_CRA 65281u
#define DRAGON64_PIA0_DB 65282u
#define DRAGON64_PIA0_CRB 65283u
#define DRAGON64_PIA1_DA 65312u
#define DRAGON64_PIA1_CRA 65313u
#define DRAGON64_PIA1_DB 65314u
#define DRAGON64_PIA1_CRB 65315u
#define DRAGON64_SAM_BASE 65472u

// --- dragon64.lib: text screen -----------------------------------------------------------------

// Fills the whole screen with spaces and homes the cursor (row 0, column 0) that
// dragon64_putchar()/dragon64_print()/dragon64_newline() track.
void dragon64_cls();
// Writes one character at (row, col), both 0-based, encoded as this file's header describes; no
// bounds checking. Doesn't move the dragon64_putchar() cursor.
void dragon64_putc(int row, int col, unsigned char c);
// Stores a raw VDG code at (row, col): $00-$3F inverse character, $40-$7F normal character,
// $80-$FF semigraphics-4 block. No bounds checking.
void dragon64_putraw(int row, int col, unsigned char code);
// Returns the raw VDG code at (row, col).
unsigned char dragon64_getraw(int row, int col);
// Writes a NUL-terminated string left to right starting at (row, col), via dragon64_putc();
// does not wrap or clip, and doesn't move the dragon64_putchar() cursor.
void dragon64_puts(int row, int col, char *s);

// Moves dragon64_putchar()'s cursor to (row, col), both 0-based; no bounds checking.
void dragon64_gotoxy(int row, int col);
// Scrolls the whole screen up one row and fills the bottom row with spaces. Doesn't move the
// cursor.
void dragon64_scroll();
// Moves the cursor to column 0 of the next row, scrolling first if it was on the bottom row.
void dragon64_newline();
// Writes one character at the cursor and advances it, wrapping and scrolling at the edges; '\n'
// calls dragon64_newline() instead.
void dragon64_putchar(unsigned char c);
// Writes a NUL-terminated string via dragon64_putchar().
void dragon64_print(char *s);

// Semigraphics on the text screen, the same 64x32 grid as BASIC's SET/RESET/POINT: each cell
// holds 2x2 elements (bit 3 top-left, bit 2 top-right, bit 1 bottom-left, bit 0 bottom-right)
// sharing one color in bits 6-4. Colors are 1-8: green, yellow, blue, red, buff, cyan, magenta,
// orange.
//
// Lights element (x, y), x 0-63 and y 0-31, and sets its cell's color to `color` (1-8). A cell
// that held a character becomes an empty black block first.
void dragon64_set(int x, int y, int color);
// Turns element (x, y) off. A cell that held a character becomes an empty black block.
void dragon64_reset(int x, int y);
// Returns -1 if element (x, y)'s cell holds a character, 0 if the element is off, otherwise its
// cell's color (1-8).
int dragon64_point(int x, int y);

// --- dragon64_input.lib: keyboard, joysticks, fire buttons -------------------------------------

#define DRAGON64_KEY_BREAK 3
#define DRAGON64_KEY_LEFT 8
#define DRAGON64_KEY_RIGHT 9
#define DRAGON64_KEY_DOWN 10
#define DRAGON64_KEY_CLEAR 12
#define DRAGON64_KEY_ENTER 13
#define DRAGON64_KEY_UP 94

// Strobes keyboard column `col` (0-7) and returns its row bits, 1 for each key held: bit n is
// row n (0-6). A row that already reads low with no column selected (a held fire button pulls
// row 0 or 1 low) is reported as 0. Leaves every column deselected afterwards.
unsigned char dragon64_kbd_column(int col);
// Returns 1 if the key at matrix (row, col) is held, otherwise 0.
int dragon64_key_down(int row, int col);
// Returns 1 if any key other than SHIFT is held, otherwise 0.
int dragon64_any_key();
// Returns the code of the first held key in matrix order (column 0-7, then row 0-6), or 0 when
// none is held; doesn't wait. Letters are uppercase ASCII; ENTER, CLEAR, BREAK and the arrows
// return the DRAGON64_KEY_* codes BASIC uses. With SHIFT held, digits and punctuation give
// their shifted keycap symbols (SHIFT+1 '!', ... SHIFT+9 ')', ':' '*', ';' '+', ',' '<', '-' '=',
// '.' '>', '/' '?'); SHIFT doesn't change any other key.
int dragon64_inkey();
// Waits until a key is pressed, then until every key is released, and returns the
// dragon64_inkey() code it saw.
int dragon64_getkey();
// Reads analog multiplexer input `axis` (0-3) as 0-63; BASIC's JOYSTK numbers them 0 right
// joystick horizontal, 1 right vertical, 2 left horizontal, 3 left vertical. Sound output is
// disabled during the read, and the multiplexer, DAC and sound-enable settings are restored
// afterwards.
int dragon64_joystick(int axis);
// Returns 1 if the fire button on PIA0 port A bit `n` (0 or 1) is held, otherwise 0.
int dragon64_button(int n);

// --- dragon64_sound.lib: the 6-bit DAC ---------------------------------------------------------

// Routes the DAC to the TV sound (multiplexer select lines both 0) and enables sound output.
void dragon64_sound_on();
// Disables sound output.
void dragon64_sound_off();
// Sets the DAC to `level` (0-63, masked), leaving the printer strobe bit as it was.
void dragon64_dac(int level);
// Plays a square wave on the DAC between 0 and `volume` (0-63): `cycles` periods, each half
// period `half_period` iterations of a delay loop. Pitch therefore depends on code speed, not a
// fixed unit of time. Turns sound on first and leaves it on.
void dragon64_tone(int half_period, int cycles, int volume);

// --- dragon64_video.lib: display modes, bitmap graphics ----------------------------------------

// Display modes for dragon64_video_mode(): VDG mode and SAM mode together, as width x height x
// colors. BASIC's PMODE 0-4 are DRAGON64_MODE_RG2, CG3, RG3, CG6 and RG6.
#define DRAGON64_MODE_TEXT 0
#define DRAGON64_MODE_CG1 1
#define DRAGON64_MODE_RG1 2
#define DRAGON64_MODE_CG2 3
#define DRAGON64_MODE_RG2 4
#define DRAGON64_MODE_CG3 5
#define DRAGON64_MODE_RG3 6
#define DRAGON64_MODE_CG6 7
#define DRAGON64_MODE_RG6 8

// A 512-byte-aligned graphics page large enough for any mode: DragonDOS's first graphics page
// ($0C00-$23FF). Without DragonDOS, BASIC's graphics pages start at $0600 instead, and a 6K mode
// here also covers the first 1.5K of BASIC's program area.
#define DRAGON64_GFX_PAGE 3072u

// Selects display mode `mode` (DRAGON64_MODE_*), setting the VDG's A/G and GM2-GM0 bits on
// PIA1 port B ($FF22 bits 7-4, keeping bits 2-0, so the ROM select is untouched) and the SAM's V2-V0, plus the color set `css`
// (0 or 1, $FF22 bit 3). Text mode with css 0 is green, css 1 orange; in graphics modes css
// picks green/yellow/blue/red or buff/cyan/magenta/orange (4-color) and green or buff
// (2-color). An unknown mode is ignored. Doesn't move the display start - see
// dragon64_video_base().
void dragon64_video_mode(int mode, int css);
// Sets the display start address (the SAM's F6-F0 offset, in 512-byte units, so `addr` is
// rounded down to a multiple of 512) used by the VDG and by dragon64_gfx_*(). The text screen
// is at DRAGON64_VIDEO_BASE.
void dragon64_video_base(unsigned addr);
// Returns the current mode, as last given to dragon64_video_mode() (DRAGON64_MODE_TEXT at
// start-up).
int dragon64_get_mode();
// Returns the current mode's width and height in pixels (32 and 16 for text).
int dragon64_gfx_width();
int dragon64_gfx_height();
// Fills the current graphics page with `color` (0-1 in 2-color modes, 0-3 in 4-color modes).
// Does nothing in text mode.
void dragon64_gfx_cls(int color);
// Sets pixel (x, y) of the current graphics page to `color`; coordinates outside the current
// mode and text mode are ignored.
void dragon64_gfx_pset(int x, int y, int color);
// Returns pixel (x, y)'s color, or -1 for coordinates outside the current mode or text mode.
int dragon64_gfx_point(int x, int y);

// --- dragon64_io.lib: printer, cassette, timer -------------------------------------------------

// Returns 1 while the printer's busy line (PIA1 port B bit 0) is high, otherwise 0.
int dragon64_printer_busy();
// Waits until the printer isn't busy, puts `c` on the printer data lines (PIA0 port B, shared
// with the keyboard columns) and pulses the strobe; sends `c` unchanged, with no line-ending
// translation. Leaves every keyboard column deselected afterwards.
void dragon64_printer_putc(unsigned char c);
// Sends a NUL-terminated string via dragon64_printer_putc().
void dragon64_printer_print(char *s);

// Turns the cassette motor relay (PIA1 CA2) on or off.
void dragon64_motor_on();
void dragon64_motor_off();

// Cassette block types, as BASIC writes them.
#define DRAGON64_BLOCK_HEADER 0
#define DRAGON64_BLOCK_DATA 1
#define DRAGON64_BLOCK_EOF 255

// Returns 1 when BASIC is running in 64K mode, 0 in 32K mode. It tells them apart by writing
// the complement of the byte at $A000 back to it, with interrupts masked, and seeing whether it
// sticks: $A000 is the 32K-mode ROM in map type 0 and RAM in map type 1. The byte is restored
// before interrupts are unmasked.
int dragon64_basic_64k();

// The cassette block routines below call BASIC through the indirect jump table of the mode it
// is running in (found by dragon64_basic_64k() at each dragon64_cas_*_start()): $A004 CSRDON,
// $A006 BLKIN, $A008 BLKOUT and $A00C WRTLDR in 32K mode, and the same entries at $E004-$E00D
// in 64K mode. The ROM's block routines mask IRQ and FIRQ and leave them masked;
// dragon64_cas_stop() restores the masks the last dragon64_cas_*_start() found.
//
// Turns the motor on and writes the leader that must precede the first block (the ROM's
// WRLDR).
void dragon64_cas_write_start();
// Writes one block of `len` bytes (0-255) of type `type` from `buf` (the ROM's WRBLK).
void dragon64_cas_write_block(int type, unsigned char *buf, int len);
// Turns the motor on and synchronises with the tape (the ROM's CASSON).
void dragon64_cas_read_start();
// Reads the next block into `buf` (which needs room for 255 bytes) with the ROM's RDBLK.
// Returns 0 on success, 1 for a checksum error or 2 if the data didn't read back from memory.
int dragon64_cas_read_block(unsigned char *buf);
// The type and length of the block last read by dragon64_cas_read_block().
int dragon64_cas_block_type();
int dragon64_cas_block_length();
// Turns the motor off and restores the condition codes the last dragon64_cas_*_start() found.
void dragon64_cas_stop();

// BASIC's TIMER count ($0112-$0113), advanced by BASIC's IRQ handler once per field.
unsigned dragon64_timer();
void dragon64_set_timer(unsigned value);

// --- dragon64_serial.lib: the 6551 ACIA --------------------------------------------------------

// The ACIA's registers. $FF04 is the transmit data register when written and the receive data
// register when read; writing $FF05 is a programmed reset (it clears command register bits 4-0
// and the overrun flag) and reading it gives the status register.
#define DRAGON64_ACIA_DATA 65284u
#define DRAGON64_ACIA_STATUS 65285u
#define DRAGON64_ACIA_COMMAND 65286u
#define DRAGON64_ACIA_CONTROL 65287u

// Status register bits.
#define DRAGON64_SERIAL_PARITY_ERROR 1
#define DRAGON64_SERIAL_FRAMING_ERROR 2
#define DRAGON64_SERIAL_OVERRUN 4
#define DRAGON64_SERIAL_RX_FULL 8
#define DRAGON64_SERIAL_TX_EMPTY 16
#define DRAGON64_SERIAL_DCD 32
#define DRAGON64_SERIAL_DSR 64
#define DRAGON64_SERIAL_IRQ 128

// Baud rates: the control register's bits 3-0, from the ACIA's 1.8432MHz crystal. BASIC sets
// 1200 baud at power-up.
#define DRAGON64_BAUD_50 1
#define DRAGON64_BAUD_75 2
#define DRAGON64_BAUD_110 3
#define DRAGON64_BAUD_135 4
#define DRAGON64_BAUD_150 5
#define DRAGON64_BAUD_300 6
#define DRAGON64_BAUD_600 7
#define DRAGON64_BAUD_1200 8
#define DRAGON64_BAUD_1800 9
#define DRAGON64_BAUD_2400 10
#define DRAGON64_BAUD_3600 11
#define DRAGON64_BAUD_4800 12
#define DRAGON64_BAUD_7200 13
#define DRAGON64_BAUD_9600 14
#define DRAGON64_BAUD_19200 15

// Resets the ACIA and sets it up for polled I/O at `baud` (DRAGON64_BAUD_*, masked to 1-15):
// 8 data bits, 2 stop bits, no parity (BASIC's own format), the internal baud rate generator
// for both directions, DTR and RTS asserted, and the transmit and receive interrupts disabled
// so the ACIA never raises an IRQ. Control register $90 | baud, command register $0B.
void dragon64_serial_init(int baud);
// Changes only the baud rate, as BASIC's POKE &HFF07,(PEEK(&HFF07) AND &HF0) OR B does.
void dragon64_serial_set_baud(int baud);
// Returns the status register (DRAGON64_SERIAL_* bits). Reading it doesn't clear the error
// bits; reading the received byte does.
int dragon64_serial_status();
// Returns 1 if a received byte is waiting, otherwise 0.
int dragon64_serial_rx_ready();
// Returns 1 if the transmit data register can take another byte, otherwise 0.
int dragon64_serial_tx_ready();
// Waits until the transmit data register is empty, then writes `c` to it. The ACIA sends only
// while its CTS input is low, so this waits for as long as the other end holds CTS high.
void dragon64_serial_putc(unsigned char c);
// Sends a NUL-terminated string via dragon64_serial_putc(), with no line-ending translation.
void dragon64_serial_print(char *s);
// Waits until a byte has been received and returns it.
int dragon64_serial_getc();
// Returns the received byte if one is waiting, otherwise -1; doesn't wait.
int dragon64_serial_poll();

#endif
