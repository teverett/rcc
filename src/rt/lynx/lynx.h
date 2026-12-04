#ifndef RCC_RT_LYNX_H
#define RCC_RT_LYNX_H

// Camputers Lynx (48K/96K) runtime for rcc's Z80 backend (--target=z80-lynx - see
// src/linker/factory/LynxLinkerFactory.h's own header comment for why this needs its own target
// rather than reusing plain `z80`/`--base`).
//
// Port numbers come from MAME's own machine driver (github.com/mamedev/mame,
// src/mame/camputers/camplynx.cpp's lynx48k_io address map) - there is no Camputers-published
// technical reference bundled with this project to cross-check them against, the same situation
// src/rt/mtx/mtx.h's own header comment describes for the Memotech MTX.
//
// Like every other port-mapped rt/ library in this project (see src/rt/coleco/coleco.c's own
// header comment for why), a C expression can't name a Z80 port directly, so every primitive
// below stages its byte through a global and issues the IN/OUT immediately around it.
//
// The Lynx's own memory-paging hardware (port $7F, a write-only register XORed with $31 before
// use - see camplynx.cpp's own port7f_w()) switches eight independent 8K windows between ROM and
// several banks of RAM, including video RAM. LynxLinkerFactory.cpp links at $6000 and never
// writes to this port: camplynx.cpp's own machine_reset() already calls port7f_w(0) itself, and
// that same function's own bank-select arithmetic resolves a raw $00 write (with the keyboard/
// sound port $80 also left at its own reset value of $00) to one contiguous, read/write 32K RAM
// window at $6000-$DFFF, so this target's SP and base both land inside it with no further setup.
// Every *other* bank code that function accepts - including every one that reaches video RAM -
// resolves to a different, non-contiguous set of windows (and, for several codes, leaves some or
// all of the address space unwritable - see that function's own `m_wbyte` computation), so
// decoding the rest of it well enough to pick a safe video RAM write primitive isn't attempted
// here.
//
// Deliberately not covered, for that reason: any video RAM write primitive, and any single
// default 6845 register table that would make one actually display something (the CRTC's own
// timing is entirely soft-programmed by whatever ROM/software sets it up - there's no fixed
// hardware default this library could poke in its place); and any symbolic keymap -
// camplynx.cpp's own INPUT_PORTS_START(lynx48k) block has the real per-bit key assignments, but
// transcribing all ten lines (LINE0-LINE9) wasn't done here, so lynx_kbd_line() below returns the
// raw matrix byte, undecoded.

// --- Video (Motorola 6845 CRTC) --------------------------------------------

// Selects CRTC register `reg` (0-17) for a following lynx_crtc_write()/lynx_crtc_read(), via the
// address port ($86).
void lynx_crtc_select(unsigned char reg);
// Writes `value` to whichever CRTC register lynx_crtc_select() last selected, via the data port
// ($87).
void lynx_crtc_write(unsigned char value);
// Reads back whichever CRTC register lynx_crtc_select() last selected, via the data port ($87) -
// only some 6845 registers are actually readable; see a 6845 reference for which.
unsigned char lynx_crtc_read();
// Reads the CRTC's status register via the address port ($86).
unsigned char lynx_crtc_status();

// Selects CRTC register `reg` and writes `value` to it in one call.
void lynx_crtc_write_reg(unsigned char reg, unsigned char value);
// Selects CRTC register `reg` and reads it back in one call.
unsigned char lynx_crtc_read_reg(unsigned char reg);

// --- Keyboard (10-line matrix) ----------------------------------------------

// Reads keyboard matrix line `line` (0-9 - ports $080/$180/$280/.../$980, decoded on their own
// low 12 bits only, so this needs the Z80's own IN A,(C) with an explicit, zeroed-out upper
// address byte rather than IN A,(n)'s literal port form, whose own upper address byte rides along
// with whatever was last left in A), raw and undecoded: bit N is 0 while the key at column N of
// this line is held down (active low), per camplynx.cpp's own LINE0-LINE9 input ports.
unsigned char lynx_kbd_line(unsigned char line);

// --- Sound (6-bit DAC) -------------------------------------------------------

// Writes a value to the sound DAC's own port ($84); only bits 0-5 are wired to the real 6-bit
// DAC, so callers should pass 0-63.
void lynx_sound_write(unsigned char value);

#endif
