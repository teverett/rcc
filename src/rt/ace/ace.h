#ifndef RCC_RT_ACE_H
#define RCC_RT_ACE_H

// Jupiter Ace runtime for rcc's Z80 backend, linked with --platform=z80-raw (or --format=ace for
// the native cassette "bytes file" layout - see src/fileformat/ace/AceFormat.h) the same way
// src/rt/sol20/ is: a flat binary loaded/entered directly at $8000 (kZ80BaseAddress), with no
// FORTH ROM warm-start, no dictionary, and no `asm{}` call into the ROM at all. The Ace's ROM is
// an 8KB FORTH interpreter/compiler (see jupiter-ace.co.uk's own "Memory Map" page), not a BASIC
// or monitor with a documented, stable subroutine-call ABI the way a BIOS call table is (compare
// src/rt/msx/'s CHPUT/CHGET) - every primitive below reaches real, documented Ace hardware
// directly instead, the same "no firmware call, just the address/port map" approach
// src/rt/cpc/'s Gate Array/AY-3-8912 primitives and src/rt/zxspectrum/'s ULA primitives take.
//
// This runtime assumes the 48K RAM expansion (RAM $4000-$FFFF), the same "assume the platform's
// maximum real configuration" convention src/rt/zxspectrum/ uses for the 48K Spectrum: the
// unexpanded Ace's own built-in 3K ($2000-$3FFF) ends well below $8000, this backend's own fixed
// link base, and below $FF00, its own fixed hardware-stack address (see Z80Codegen.cpp's own
// header comment) - neither fits without the expansion.
//
// Memory map (jupiter-ace.co.uk's own "Memory Map" page, cross-checked against k1.spdns.de's own
// transcription of the same ROM-derived map):
//   $0000-$1FFF  ROM (8K): the FORTH system, not reached by this runtime at all.
//   $2400-$26FF  Display file: 768 bytes, one byte per character cell, 32 columns by 24 rows,
//                row-major (byte 0 is row 0/column 0). Bit 7 of a cell selects inverse video;
//                bits 6-0 select one of the 128 character definitions. Plain memory, no `asm{}`
//                needed - like src/rt/trs80/'s video RAM.
//   $2700        Always reads back 0 on real hardware (the page's own documented behavior); nothing
//                here depends on it, listed only because it falls inside the display/workspace
//                region above.
//   $2C00-$2FFF  Character set RAM: 128 character definitions, 8 bytes each (one byte per pixel
//                row of an 8x8 cell). Write-only - the page states this plainly ("these can be
//                changed...but cannot be read back again"): the video circuitry reads character
//                data back out through a separate, CPU-inaccessible mirror, not through this same
//                address range, so this runtime only ever writes here, never reads.
//   $3C00-$3C3F  System variables (FP_WS/LISTS/RAM/HOLD/SCRAPS/INSCRN/CURSOR/ENDBUF/L_HALF/
//                KEYCOD/KEYCNT/STATIN/EXWRCH/FRAMES/XCOORD/YCOORD/CURRENT/CONTEXT/VOCLNK/STKBOT/
//                SPARE/ERR_NO/FLAGS/BASE), all FORTH-interpreter bookkeeping - not touched here,
//                since this runtime never enters FORTH.
//
// I/O: a single port, $FE (k1.spdns.de's own ROM "io.txt" transcription: "There is only one io
// port: $FE"), shared three ways:
//   - Keyboard: the high byte of the port address (A for `in a,(n)`/`out (n),a`, since a real
//     Z80's `IN`/`OUT` put that operand on the address bus's own upper byte too) selects one of 8
//     half-rows, active low; the low 5 bits of an `IN` from $FE report that half-row's own 5 keys,
//     also active low - the exact same "half-row select on the upper address byte" hardware quirk
//     src/rt/zx81/'s own zx81_key_row() and src/rt/zxspectrum/'s own zx_key_row() use, just with
//     the Ace's own matrix layout (io.txt's own table): $FE=Shift/SymShift/Z/X/C, $FD=A/S/D/F/G,
//     $FB=Q/W/E/R/T, $F7=1/2/3/4/5, $EF=0/9/8/7/6, $DF=P/O/I/U/Y, $BF=Enter/L/K/J/H,
//     $7F=Space/M/N/B/V.
//   - Speaker: every `OUT`/`IN` on this port clicks the speaker's diaphragm, out on a write, in on
//     a read (io.txt's own wording) - so ace_speaker_out() below (one `OUT`) is both "set the
//     tape-output bit" and "click the speaker" at once; there's no separate speaker-enable bit to
//     set first.
//   - Tape: bit 3 of a byte written to $FE drives MIC-OUT (tape output); bit 5 of a byte read from
//     $FE reports EAR-IN (tape input).
//
// Keyboard reading is offered only as the raw half-row primitive (ace_key_row()), the same
// "undecoded raw bits, no ASCII table" choice src/rt/zx81/zx81.h's own header comment makes for
// the same reason: nothing consulted while writing this runtime describes the ROM's own
// debouncing/multi-key-rejection behavior precisely enough to reproduce here, so this runtime
// reads the matrix directly rather than guess at decoding it.

#define ACE_DISPLAY_BASE 9216u  // $2400
#define ACE_COLS 32
#define ACE_ROWS 24

#define ACE_CHARSET_BASE 11264u  // $2C00
#define ACE_CHAR_BYTES 8         // bytes per character definition (one per pixel row)

#define ACE_PORT 0xFEu
#define ACE_EAR_IN_BIT 0x20u  // bit 5 of a byte read from $FE: the tape EAR-IN line
#define ACE_MIC_OUT_BIT 0x08u  // bit 3 of a byte written to $FE: the tape MIC-OUT line

// --- Video (display file) ----------------------------------------------

// Fills the whole 32x24 display file with spaces (ASCII 32) and homes the cursor
// ace_putchar()/ace_print() track (row 0, column 0). Doesn't touch Character set RAM.
void ace_cls();
// Writes one character code at (row, col), both 0-based, straight into the display file; no
// bounds checking. Bit 7 of `c` selects inverse video, per the display file's own documented
// layout. Doesn't touch or move the ace_putchar() cursor.
void ace_putc(int row, int col, unsigned char c);
// Writes a NUL-terminated string left to right starting at (row, col), via ace_putc(); doesn't
// wrap or clip at the screen's own edges, and doesn't touch or move the ace_putchar() cursor.
void ace_puts(int row, int col, char *s);
// Moves ace_putchar()'s own cursor to (row, col), both 0-based; no bounds checking.
void ace_gotoxy(int row, int col);
// Scrolls the whole display file up by one row (row 0's own contents are lost), via ace_putc(),
// filling the newly-exposed bottom row with spaces. Doesn't move the cursor.
void ace_scroll();
// Moves the cursor to column 0 of the next row, scrolling via ace_scroll() first if the cursor
// was already on the bottom row.
void ace_newline();
// Writes one character at the cursor and advances it one column, via ace_putc(); a '\n' instead
// calls ace_newline() and writes nothing. Wraps to the next row (scrolling if needed) once the
// cursor would otherwise run past the last column.
void ace_putchar(unsigned char c);
// Writes a NUL-terminated string via ace_putchar(), one character at a time.
void ace_print(char *s);

// --- Character set (user-definable font) --------------------------------

// Redefines character `code` (0-127) to the 8-byte pixel pattern `pattern` (one byte per pixel
// row, MSB-first across the 8 columns), by writing straight to Character set RAM - the ROM's own
// character generator is entirely RAM-resident and writable, unlike src/rt/zx81/'s/
// src/rt/zxspectrum/'s own ROM-resident, read-only fonts. Write-only, per this file's own header
// comment: there is no ace_read_char() to pair with it, since the hardware itself can't read
// Character set RAM back.
void ace_define_char(unsigned char code, unsigned char *pattern);

// --- Keyboard ------------------------------------------------------------

// Reads one of the keyboard matrix's 8 half-rows raw (0-7, in the port-$FE/$FD/$FB/$F7/$EF/$DF/
// $BF/$7F order this file's own header comment's table lists). Bits 0-4 of the result are that
// half-row's own 5 keys (0 = pressed, active-low); bits 5-7 are undefined (this is also where the
// EAR-IN bit lands on a real machine - see ACE_EAR_IN_BIT). No ASCII decode - see this file's own
// header comment for why.
unsigned char ace_key_row(unsigned char row);

// --- Speaker / tape (port $FE) -------------------------------------------

// Writes one byte straight to port $FE: clicks the speaker's diaphragm out, and drives MIC-OUT
// (tape output) from bit 3 of `value` - pass 0/ACE_MIC_OUT_BIT (or any other byte; only bit 3 is
// documented as meaningful) to control just the tape-output line, since there's no separate
// speaker-enable bit to set. This is also this runtime's own tape-output primitive: see this
// file's own header comment for why the two are the same hardware operation.
void ace_speaker_out(unsigned char value);
// Convenience wrapper for ace_speaker_out(0) - a bare speaker click with MIC-OUT left low, for
// software-timed tone generation (the caller supplies its own delay loop between clicks; this
// runtime has no cycle-exact timing primitive of its own, the same "no racing the beam here"
// scope limit src/rt/zxspectrum/'s own header comment gives for beeper tone generation).
void ace_click();
// Reads port $FE and returns the byte unchanged - clicks the speaker's diaphragm in as a side
// effect of the read itself (see this file's own header comment); bit 5 (ACE_EAR_IN_BIT) is the
// only documented bit of the result (the tape EAR-IN line).
unsigned char ace_ear_in();

#endif
