#ifndef RCC_RT_SORDM5_H
#define RCC_RT_SORDM5_H

// Sord M5 runtime for rcc's Z80 backend (--target=z80-sordm5 - see
// src/linker/factory/SordM5LinkerFactory.h's own header comment for why this needs its own
// target rather than reusing plain `z80`/`--base`, the "machine convention, not a new backend"
// shape `z80` (sms/gg) already use).
//
// The M5's own monitor ROM maps a cartridge's ROM straight into its own fixed window,
// $2000-$6FFF (up to 20KB), and jumps there on reset with no header or signature to check first
// - unlike z80-coleco's BIOS-readable cartridge header or z80-msx's "AB" signature (see MAME's
// src/mame/sord/m5.cpp, the m5_mem address map's own `install_read_handler(0x2000, ...)` call
// plus its cart_window_r()/install_rom(0x0000, 0x1fff, ...) calls for the monitor ROM at
// $0000-$1FFF). Internal RAM is $7000-$7FFF (4K) - the only writable memory a plain cartridge
// (no RAM-expansion cart) has - so SordM5LinkerFactory.cpp's own entry stub sets SP there, not
// the plain `z80` entry stub's own $FF00 (unmapped on a real M5 outside a RAM cart).
//
// Every piece of hardware this file touches - the TMS9918 VDP, the SN76489 sound chip, and the
// keyboard matrix - is port-mapped (IN/OUT, not a memory address), reached the same "stage one
// byte through a global, IN/OUT immediately around it" way src/rt/coleco/coleco.c and
// src/rt/sms/sms.c do (see coleco.c's own header comment for why a C expression can't name a
// port directly). Port numbers (VDP $10/$11, sound $20, keyboard rows $30-$36, joystick $37)
// come from MAME's own m5_io address map (src/mame/sord/m5.cpp); there is no Sord-published
// technical reference bundled with this project to cross-check them against.
//
// Deliberately not covered, for the same "no byte-identical ROM/BIOS to verify against" reason
// z80 (sms/gg)'s own header comment gives: any text/tile output (a cartridge boots straight into
// user code, and no Sord technical manual bundled here confirms what VDP mode/font, if any, the
// monitor leaves set up before jumping to $2000 - unlike z80-coleco's documented BIOS state),
// the Centronics printer port ($40) and the i8255 PPI ($70-$73) behind it, and the cassette
// interface ($50) - none of their handshake protocols are described in any source consulted.

// --- VDP (TMS9918) -------------------------------------------------------

// Writes one byte to the VDP's data port ($10) at whatever address the VDP's own internal
// pointer currently holds (set by sordm5_vdp_set_write_address() below), which then
// auto-increments.
void sordm5_vdp_write_byte(unsigned char value);
// Reads one byte from the VDP's data port ($10), from whatever address
// sordm5_vdp_set_read_address() last set.
unsigned char sordm5_vdp_read_byte();
// Writes one byte to the VDP's control port ($11) - either half of a register-write or
// address-set sequence (see the functions below).
void sordm5_vdp_out_ctrl(unsigned char value);
// Reads the VDP's status register via its control port ($11).
unsigned char sordm5_vdp_in_ctrl();

// Sets VDP register `reg` (0-7) to `value`, via the two-byte value-then-register(|$80) sequence
// every VDP register write needs.
void sordm5_vdp_write_reg(unsigned char reg, unsigned char value);
// Sets the VDP's internal address pointer to `addr` for a following sordm5_vdp_write_byte()
// (or several - the pointer auto-increments).
void sordm5_vdp_set_write_address(unsigned int addr);
// Same, for a following sordm5_vdp_read_byte().
void sordm5_vdp_set_read_address(unsigned int addr);

// --- Keyboard -------------------------------------------------------------

// Reads keyboard row `row` (0-6, ports $30-$36/Y0-Y6), raw and undecoded: bit N is set while
// the key at column N of that row is held down, 0 otherwise - matching MAME's own m5_io.cpp,
// which maps these ports straight through to its IPT_KEYBOARD ioports with no inverter in
// between (no Sord technical manual bundled here to confirm this is real hardware's own sense
// too, rather than just MAME's abstraction of it).
unsigned char sordm5_keyboard_row(unsigned char row);
// Reads the joystick port ($37), raw and undecoded.
unsigned char sordm5_joystick();

// --- Sound (SN76489) -------------------------------------------------------

// Writes one byte directly to the SN76489's single write port ($20).
void sordm5_out_sound(unsigned char value);

#endif
