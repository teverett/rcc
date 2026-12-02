#ifndef RCC_RT_ZXSPECTRUM_H
#define RCC_RT_ZXSPECTRUM_H

// 48K ZX Spectrum runtime for rcc's Z80 backend (--target=z80, --format=sna - see
// src/fileformat/sna/SnaFormat.h's own header comment for why no separate target exists).
//
// Deliberately not covered, with the real reason in each case:
//  - The ROM's print/character routines (`RST $16`, $0010) and anything else that depends on the
//    ROM's own system variables: a `.sna` snapshot boots straight into user code via the
//    "bootstrap trick" (see SnaFormat.h), never running the ROM's own reset sequence first, so
//    the system variables `RST $16` depends on (current output channel, stream data, etc.) are
//    never actually initialized the way a real boot would leave them - faking a byte-correct
//    copy of that state is substantially more work than this runtime attempts.
//  - Tone/pitch generation on the beeper (port $FE bit 4) and decoding a tape signal from the
//    EAR input (bit 6 of an `IN $FE`): both need a precisely cycle-timed loop - the real hardware
//    only produces a sound/carries tape data through exact toggle timing, which this backend's
//    ordinary C codegen can't promise, the same "racing the beam" problem `examples/
//    6502-atari2600/` and `docs/platforms.md`'s own `atari2600`/`2a03` entries describe.
//    `zx_set_speaker()`, `zx_set_mic()` and `zx_ear()` below are the raw, untimed primitives the
//    hardware actually offers; building a tone or a tape loader on top of them is left to the
//    caller's own timing.
//  - Waiting for the frame interrupt, and any other use of interrupts: the snapshot's header
//    leaves interrupts disabled (IFF1/IFF2 clear) and this runtime never enables them. Enabling
//    them in interrupt mode 1 hands control to the ROM's handler at $0038 every frame, which
//    updates the FRAMES/keyboard system variables through IY - a register neither the `.sna`
//    bootstrap nor this backend's codegen ever sets to the ROM's expected $5C3A.
//  - The AY-3-8912 sound chip: only the 128K models have one; the 48K Spectrum's only sound
//    output is the beeper.
//  - Reading back the border color: port $FE's output bits can't be read, and the ROM's copy
//    (BORDCR) is a system variable the `.sna` bootstrap never initializes.
//
// The Kempston joystick interface (port $1F) is a third-party add-on, not part of every 48K
// Spectrum; `zx_kempston()` reads it, and returns undefined (floating-bus) data on a machine
// without one. A Sinclair Interface 2 joystick needs no function of its own: it reads as keys 1-5
// and 6-0, i.e. `zx_key_row(3)` and `zx_key_row(4)`.
//
// Port $FE's output side is shared by the border color (bits 0-2), the MIC output (bit 3), and the
// speaker (bit 4) - and it can't be read back (an `IN $FE` returns the keyboard/EAR inputs
// instead). `zx_set_border()`, `zx_set_mic()` and `zx_set_speaker()` all go through a shared
// shadow byte (`zx_ula_shadow`) so setting one never clobbers the others' last-written bits. The
// shadow starts at border 7 (white), the border color the `.sna` header sets.

// --- Border / speaker (port $FE) ---------------------------------------

// Sets the border to one of the 8 standard colors (0=black .. 7=white; only bits 0-2 of the ULA
// port are meaningful here).
void zx_set_border(unsigned char color);
// Sets (`on` != 0) or clears (`on` == 0) the beeper output bit (bit 4) - a single, untimed
// toggle, not a tone; see this file's own header comment for why pitch generation isn't
// attempted here.
void zx_set_speaker(unsigned char on);
// Sets (`on` != 0) or clears (`on` == 0) the MIC/tape output bit (bit 3) - a single, untimed
// toggle.
void zx_set_mic(unsigned char on);
// Returns the current level of the EAR input (bit 6 of `IN $FE`) as 1 or 0 - one untimed read,
// with no keyboard half-row selected. With no tape signal present, the level follows the last
// MIC/speaker bits written, differently on Issue 2 and Issue 3 boards.
unsigned char zx_ear();

// --- Kempston joystick (port $1F, optional interface) -------------------

#define ZX_KEMPSTON_RIGHT 1
#define ZX_KEMPSTON_LEFT 2
#define ZX_KEMPSTON_DOWN 4
#define ZX_KEMPSTON_UP 8
#define ZX_KEMPSTON_FIRE 16

// Reads the Kempston interface's raw state: active-high ZX_KEMPSTON_* bits (1 = pressed). Only
// meaningful with the interface fitted - see this file's own header comment.
unsigned char zx_kempston();

// --- Keyboard (ports $FEFE/$FDFE/.../$7FFE) -----------------------------

// Reads one of the 8 keyboard half-rows raw - row 0 is port $FEFE, row 1 is $FDFE, ..., row 7 is
// $7FFE (every real key's own row/column position is the well-documented "CAPS SHIFT, Z, X, C,
// V" / ... / "0, 9, 8, 7, 6" layout - see any ZX Spectrum reference). Bits 0-4 of the result are
// the row's own 5 keys (0 = pressed, matching the real active-low hardware, unlike
// src/rt/trs80/trs80.c's own trs80_key_row(), whose matrix is active-high); bits 5-7 are always
// set. No ASCII decode - same "undecoded raw bits" convention as trs80_key_row().
unsigned char zx_key_row(unsigned char row);

// --- Screen attributes ($5800-$5AFF) ------------------------------------

#define ZX_ATTR_BASE 22528u  // $5800
#define ZX_ATTR_COLS 32
#define ZX_ATTR_ROWS 24

// Builds an attribute byte from INK/PAPER colors (0-7 each) plus BRIGHT/FLASH flags (0 or 1) -
// the real bit layout every attribute cell uses: FLASH(1) BRIGHT(1) PAPER(3) INK(3).
unsigned char zx_attr(unsigned char ink, unsigned char paper, unsigned char bright, unsigned char flash);
// Writes one attribute cell at (row, col), 0-based - a plain pointer store, since attribute
// memory is ordinary memory-mapped RAM, not a port.
void zx_set_attr(unsigned char row, unsigned char col, unsigned char attr);
// Returns the attribute cell at (row, col), 0-based.
unsigned char zx_get_attr(unsigned char row, unsigned char col);
// Fills every one of the 768 attribute cells with the same value.
void zx_fill_attrs(unsigned char attr);

// --- Screen bitmap ($4000-$57FF) ----------------------------------------

#define ZX_SCREEN_WIDTH 256
#define ZX_SCREEN_HEIGHT 192

// Sets (ink, `on` != 0) or clears (paper, `on` == 0) the pixel at (x, y) - 0 <= x < 256,
// 0 <= y < 192. Computes the real, famously non-linear ZX Spectrum screen address (each third
// of the screen is stored as 8 interleaved pixel-rows per character row, not a plain linear
// bitmap) rather than a lookup table, so it costs a handful of shifts per call, not a memory
// access pattern a real program would use for anything performance-sensitive.
void zx_set_pixel(unsigned char x, unsigned char y, unsigned char on);
// Clears the whole 6144-byte bitmap to all-paper (every pixel off).
// Returns 1 if the pixel at (x, y) is set (ink), 0 if clear (paper).
unsigned char zx_get_pixel(unsigned char x, unsigned char y);
void zx_cls_bitmap();

#endif
