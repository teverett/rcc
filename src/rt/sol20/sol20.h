#ifndef RCC_RT_SOL20_H
#define RCC_RT_SOL20_H

// Processor Technology Sol-20 runtime for rcc's Z80 backend (--target=z80), linked with
// --platform=z80-raw the same way src/rt/coco/coco.c's 6809 target is (a flat binary with no
// disk/ROM container of its own - a real Sol-20 loads one off the front panel, a cassette, or
// paper tape, through its SOLOS/CONSOL monitor's own "load" command).
//
// Unlike the Altair/IMSAI/H8's add-in S-100 boards (see src/rt/altair/altair.h's own header
// comment), the Sol-20's keyboard, Display RAM (driven by the on-motherboard VDM-1-derived video
// generator) and SDI serial port are all standard, fixed-address motherboard hardware present on
// every real Sol-20 - see Section VIII ("Theory of Operation") of the Sol Systems Manual
// (bitsavers, 730000_Sol_Systems_Manual_Jan1978.pdf) for the address decode this file follows.
//
// Display RAM ($CC00-$CFFF, 1024 bytes) is a plain 64-column by 16-row grid with no row
// interleaving, laid out exactly like src/rt/trs80/trs80.h's own TRS-80 video RAM - see that
// file's own header comment. It holds the 7-bit ASCII code for each character directly (bit 7 of
// each byte is a separate hardware cursor flag the video generator overlays on top, never
// touched here, so plain ASCII bytes display correctly either way).
//
// The keyboard, SDI serial port and sense switches are all port-mapped, reached only through the
// Z80's own `IN`/`OUT` instructions, staged through a global (`rt_a`) the same way
// src/rt/coleco/coleco.c's own header comment explains. Keyboard data (port $FC) carries the
// pressed key's 7-bit ASCII code in bits 0-6; bit 7 is a separate "special/control key" flag this
// runtime never decodes (SOLOS reserves it for keys like MODE SELECT and CLEAR with no fixed
// ASCII meaning of their own). A key's readiness is reported as bit 0 of the auxiliary status
// port ($FA), active low (0 means a key is waiting) - the same active-low convention Section
// VIII's own Theory of Operation gives the otherwise-identical parallel-port-ready bit (bit 1 of
// the same port).

#define SOL20_VIDEO_BASE 52224u  // $CC00
#define SOL20_COLS 64
#define SOL20_ROWS 16

#define SOL20_SDI_STATUS 0xF8u
#define SOL20_SDI_DATA 0xF9u
#define SOL20_SDI_DR 0x40u    // status bit 6: a byte has arrived at the SDI data port
#define SOL20_SDI_TBRE 0x80u  // status bit 7: the SDI data port is ready for the next byte out

#define SOL20_KBD_DATA 0xFCu
#define SOL20_AUX_STATUS 0xFAu
#define SOL20_AUX_KBD_READY 0x01u  // status bit 0, active low: a key is waiting at $FC

#define SOL20_SENSE_SWITCHES 0xFFu

// --- Video (Display RAM) ---------------------------------------------

// Fills the whole screen with spaces and homes the cursor (row 0, column 0) that
// sol20_putchar()/sol20_print()/sol20_newline() track.
void sol20_cls();
// Writes one character at (row, col), both 0-based; no bounds checking. Doesn't touch or move
// the sol20_putchar() cursor.
void sol20_putc(int row, int col, unsigned char c);
// Writes a NUL-terminated string left to right starting at (row, col), via sol20_putc(); does
// not wrap or clip at the screen's own edges, and doesn't touch or move the sol20_putchar()
// cursor.
void sol20_puts(int row, int col, char *s);
// Moves sol20_putchar()'s own cursor to (row, col), both 0-based; no bounds checking.
void sol20_gotoxy(int row, int col);
// Scrolls the whole screen up by one row (row 0's own contents are lost), via sol20_putc(), and
// fills the newly-exposed bottom row with spaces. Doesn't move the cursor.
void sol20_scroll();
// Moves the cursor to column 0 of the next row, scrolling via sol20_scroll() first if the cursor
// was already on the bottom row.
void sol20_newline();
// Writes one character at the cursor and advances it one column, via sol20_putc(); a '\n'
// instead calls sol20_newline() and writes nothing. Wraps to the next row (scrolling if needed)
// once the cursor would otherwise run past the last column.
void sol20_putchar(unsigned char c);
// Writes a NUL-terminated string via sol20_putchar(), one character at a time.
void sol20_print(char *s);

// --- SDI serial port --------------------------------------------------

// Reads the SDI status port ($F8) and returns it unchanged - bit 6 (SOL20_SDI_DR)/bit 7
// (SOL20_SDI_TBRE) are the only two bits this runtime ever checks.
unsigned char sol20_sdi_status();
// Writes one byte straight to the SDI data port ($F9), with no wait - the caller is responsible
// for checking SOL20_SDI_TBRE first (see sol20_sdi_putc()).
void sol20_sdi_write_data(unsigned char value);
// Reads one byte straight from the SDI data port ($F9), with no wait - the caller is responsible
// for checking SOL20_SDI_DR first (see sol20_sdi_getc()).
unsigned char sol20_sdi_read_data();
// Busy-waits on SOL20_SDI_TBRE, then writes `c` to the SDI data port.
void sol20_sdi_putc(unsigned char c);
// Writes a NUL-terminated string via sol20_sdi_putc(), one character at a time; no newline
// translation - include "\r\n" in `s` for a real terminal to start the next line at column 0.
void sol20_sdi_puts(char *s);
// Busy-waits on SOL20_SDI_DR, then returns the byte read from the SDI data port.
unsigned char sol20_sdi_getc();

// --- Keyboard ----------------------------------------------------------

// Reads the auxiliary status port ($FA) and returns it unchanged - bit 0 (SOL20_AUX_KBD_READY,
// active low) is the only bit this runtime ever checks.
unsigned char sol20_aux_status();
// Reads the keyboard data port ($FC) and returns it unchanged (bits 0-6 are the pressed key's
// ASCII code, bit 7 is the undecoded special-key flag - see this file's own header comment), with
// no wait - the caller is responsible for checking sol20_kbd_ready() first.
unsigned char sol20_kbd_read();
// Returns 1 if a key is waiting at the keyboard data port, 0 otherwise.
unsigned char sol20_kbd_ready();
// Busy-waits on sol20_kbd_ready(), then returns the waiting key's ASCII code (sol20_kbd_read()
// masked to bits 0-6).
unsigned char sol20_kbd_getc();

// --- Sense switches ------------------------------------------------------

// Reads the eight front-panel sense switches (port $FF) and returns them unchanged: a closed
// switch reads as 0, an open switch as 1.
unsigned char sol20_sense_switches();

#endif
