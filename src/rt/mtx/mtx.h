#ifndef RCC_RT_MTX_H
#define RCC_RT_MTX_H

// Memotech MTX (MTX500/MTX512) runtime for rcc's Z80 backend (--target=z80-mtx - see
// src/linker/factory/MtxLinkerFactory.h's own header comment for why this needs its own target
// rather than reusing plain `z80`/`--base`).
//
// Every port number here comes from the MEMU emulator's own source (github.com/Memotech-Bill/
// MEMU, src/memu/memu.c's OutZ80()/InZ80() port dispatch and the mem.c/vdp.c/snd.c/kbd2.c
// handlers it calls) - there is no Memotech-published technical reference bundled with this
// project to cross-check them against, the same situation src/rt/sordm5/sordm5.h's own header
// comment describes for the Sord M5.
//
// Like every other port-mapped rt/ library in this project (see src/rt/coleco/coleco.c's own
// header comment for why), a C expression can't name a Z80 port directly, so every primitive
// below stages its byte through a global and issues the IN/OUT immediately around it.
//
// The MTX's memory-paging hardware (port $00, the "IOBYTE") switches which ROM/RAM is visible
// in each 8KB chunk of the Z80's own address space - MtxLinkerFactory.cpp links at $4000 and
// never touches this port, relying on its own documented reset default (IOBYTE $00: the bottom
// $4000 is the monitor+BASIC ROM, the rest is RAM) rather than attempting to decode MEMU's own
// `mem_set_iobyte()` block-selection arithmetic, which isn't confirmed against real hardware.
//
// Deliberately not covered, for the same "no byte-identical ROM/BIOS to verify against" reason
// z80-sordm5's own header comment gives: the cassette tape interface (port $03) and the
// Centronics-style printer port (ports $00/$04) - neither one's handshake protocol is described
// in any source consulted - and the unimplemented PIO port ($07), which MEMU itself stubs out.

// --- VDP (TMS9929A/TMS9928A) ----------------------------------------------

// Writes one byte to the VDP's data port ($01) at whatever address the VDP's own internal
// pointer currently holds (set by mtx_vdp_set_write_address() below), which then auto-increments.
void mtx_vdp_write_byte(unsigned char value);
// Reads one byte from the VDP's data port ($01), from whatever address
// mtx_vdp_set_read_address() last set.
unsigned char mtx_vdp_read_byte();
// Writes one byte to the VDP's control port ($02) - either half of a register-write or
// address-set sequence (see the functions below).
void mtx_vdp_out_ctrl(unsigned char value);
// Reads the VDP's status register via its control port ($02).
unsigned char mtx_vdp_in_ctrl();

// Sets VDP register `reg` (0-7) to `value`, via the two-byte value-then-register(|$80) sequence
// every VDP register write needs.
void mtx_vdp_write_reg(unsigned char reg, unsigned char value);
// Sets the VDP's internal address pointer to `addr` for a following mtx_vdp_write_byte() (or
// several - the pointer auto-increments).
void mtx_vdp_set_write_address(unsigned int addr);
// Same, for a following mtx_vdp_read_byte().
void mtx_vdp_set_read_address(unsigned int addr);

// --- Keyboard (8x10 matrix) ------------------------------------------------

// Selects which drive (row) line(s) to scan, via the keyboard's own write port ($05) - active
// low, per MEMU's own kbd_out5()/kbd2.c comments.
void mtx_kbd_set_drive(unsigned char value);
// Reads sense lines 0-7 ($05) for whatever drive mtx_kbd_set_drive() last selected.
unsigned char mtx_kbd_sense1();
// Reads sense lines 8-9 plus two country-code bits ($06) - bits 4-7 always read zero, per MEMU's
// own kbd_in6() comment.
unsigned char mtx_kbd_sense2();

// --- Sound (SN76489A) -------------------------------------------------------

// Writes one byte directly to the SN76489A's single write port ($06).
void mtx_out_sound(unsigned char value);

#endif
