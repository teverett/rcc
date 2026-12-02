#ifndef RCC_RT_MSX2_H
#define RCC_RT_MSX2_H

// MSX2 runtime for rcc's Z80 backend (--target=z80-msx2, --format=msxrom - same cartridge
// header/entry stub as --target=z80-msx, see MsxLinkerFactory.cpp's own header comment; MSX2
// cartridges use the identical "AB" signature/INIT vector convention, so z80-msx2 reuses
// makeMsxLinker() rather than needing a linker factory of its own).
//
// Every MSX1 primitive from src/rt/msx/msx.h is reproduced here under the same name - MSX2 is
// backward compatible with the full MSX1 MAIN-ROM BIOS call table at the same addresses (see
// that file's own header comment for the CHPUT/CHGET/GTSTCK/WRTVDP/WRTVRM/RDVRM/INITXT/WRTPSG
// sourcing) - rather than shared from that directory, the same "each machine gets its own
// runtime, even when it overlaps almost completely" precedent src/rt/sms/ vs src/rt/gamegear/
// and src/rt/vic20/ vs src/rt/c64/ already set.
//
// The genuinely new primitives below reach SUB-ROM, a second ROM bank only present on MSX2 and
// up, holding routines beyond MAIN-ROM's. A SUB-ROM routine's own address can't be `call`ed
// directly - it has to go through EXTROM ($015F, in MAIN-ROM, callable directly like any MSX1
// entry point), which performs the inter-slot switch itself: IX holds the SUB-ROM address to
// run, `call EXTROM` runs it and returns normally with IY preserved (every other register is
// free, set by the called routine like any ordinary BIOS output). msx2_vram_read()/
// msx2_vram_write() are the one exception - NRDVRM/NWRVRM are themselves MAIN-ROM entries, so
// they're `call`ed directly, the same way msx.c's WRTVRM/RDVRM are.
//
// Every address/register convention below is cross-checked against two independently maintained
// transcriptions of the Konamiman MSX2 Technical Handbook's own Appendix 1 (BIOS Listing) -
// github.com/Konamiman/MSX2-Technical-Handbook and its mirror on the openMSX project's
// `mcp-openmsx` resource bundle - which agree on every address and register byte used here.
//
// What's deliberately left out: the V9938 has up to 128KB of VRAM (17 bits of address), but
// Appendix 1 never states how NRDVRM/NWRVRM/NSETRD/NSTWRT address anything past the 16-bit range
// HL alone can reach - only that MSX1's SETRD/SETWRT/RDVRM/WRTVRM/FILVRM are limited to 14 bits
// (TMS9918A's own range) while these MSX2 entries aren't limited to 14 bits, with no mention of
// a further register or system variable carrying extra high-order bits. `msx2_vram_read()`/
// `msx2_vram_write()` below are documented as reaching the full 16-bit (64KB) range only, not the
// V9938's complete 128KB - see docs/known-bugs.md for the open question. For the same reason, no
// NSETRD/NSTWRT wrapper is offered on its own - Appendix 1 only ever shows NRDVRM/NWRVRM used as
// a single address-plus-data call, the same shape WRTVRM/RDVRM already have.

// --- Console I/O (inherited from MSX1, same BIOS addresses) ---------------

// Displays one character (CHPUT, $00A2).
void msx_putc(char c);
// Writes a NUL-terminated string, one msx_putc() call per character.
void msx_puts(char *s);
// Blocking single-character read (CHGET, $009F); returns the ASCII code of the key pressed.
char msx_getc();

// --- Joystick (inherited from MSX1) ----------------------------------------

// Reads joystick/cursor-key direction (GTSTCK, $00D5); see msx.h's own header comment for why
// the returned direction byte is undecoded.
unsigned char msx_joystick(unsigned char stick);

// --- VDP (TMS9918A-compatible register/VRAM access, inherited from MSX1) --

// Writes `value` to VDP register `reg` (WRTVDP, $0047).
void msx_vdp_write_reg(unsigned char reg, unsigned char value);
// Writes one byte directly to VRAM address `addr` (WRTVRM, $004D). Only the TMS9918A's own
// 14-bit range (0-16383) is valid - use msx2_vram_write() below to reach the fuller V9938 range.
void msx_vram_write(unsigned int addr, unsigned char value);
// Reads one byte directly from VRAM address `addr` (RDVRM, $004A); same 14-bit range as above.
unsigned char msx_vram_read(unsigned int addr);
// (Re-)establishes TEXT1 mode, 40x24 characters (INITXT, $006C).
void msx_init_text_mode();

// --- PSG (AY-3-8910, inherited from MSX1) ----------------------------------

// Writes `value` to PSG register `reg` (WRTPSG, $0093).
void msx_psg_write(unsigned char reg, unsigned char value);

// --- V9938 VDP, MSX2-only --------------------------------------------------

// Writes one byte directly to VRAM address `addr` (NWRVRM, SUB-ROM-less MAIN-ROM entry $0177) -
// the MSX2-new counterpart of msx_vram_write() above, reaching the full 16-bit (0-65535) VRAM
// address range a V9938/9958 gives beyond the TMS9918A's 14-bit limit (not the complete 128KB
// range - see this file's own header comment for why).
void msx2_vram_write(unsigned int addr, unsigned char value);
// Reads one byte directly from VRAM address `addr` (NRDVRM, $0174); same 16-bit range as above.
unsigned char msx2_vram_read(unsigned int addr);

// Reads V9938 status register `reg` (0-9) (VDPSTA, SUB-ROM $0131, reached through EXTROM) -
// unlike MSX1's RDVDP (always status register 0, no selector), this can read any of the V9938's
// status registers S#0-S#9.
unsigned char msx2_vdp_read_status(unsigned char reg);

// Changes the screen mode to `mode` (0-8, including the MSX2-only graphic modes 5-8) and
// (re-)initializes the palette (CHGMDP, SUB-ROM $01B5, reached through EXTROM).
void msx2_set_screen_mode(unsigned char mode);

// Reads palette entry `color` (0-15) (GETPLT, SUB-ROM $0149, reached through EXTROM). The
// result packs the two output bytes GETPLT itself returns: the high byte is B (bits 7-4 = red
// nibble, bits 3-0 = blue nibble), the low byte is C (bits 3-0 = green nibble, bits 7-4
// unspecified by Appendix 1 - marked "x" there).
unsigned int msx2_get_palette(unsigned char color);
// Sets palette entry `index` (0-15); `red`/`blue`/`green` are each a 4-bit nibble (0-15) in the
// BIOS's own input layout - only the low nibble of each parameter is read (SETPLT, SUB-ROM
// $014D, through EXTROM).
void msx2_set_palette(unsigned char index, unsigned char red, unsigned char green, unsigned char blue);

#endif
