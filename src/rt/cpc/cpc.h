#ifndef RCC_RT_CPC_H
#define RCC_RT_CPC_H

// Amstrad CPC (464/664/6128) runtime for rcc's Z80 backend (--target=z80, --format=amsdos).
//
// Memory: a program links at plain `z80`'s default base, $8000, and its code, globals and the
// backend's scratch cells form one contiguous image that AMSDOS loads into RAM, so every
// writable variable is in RAM. The image must end below $A67C (the bottom of AMSDOS's and the
// firmware's own RAM, $A67C-$BFFF on a disc system), which leaves about 9.8KB for a program;
// nothing checks this at link time (see docs/known-bugs.md).
//
// Every primitive drives the hardware directly; no firmware routine is called. The CPC decodes
// I/O addresses on the upper address byte only (A15-A8), so every port access is an
// `OUT (C),r`/`IN r,(C)` with B holding the device's port: $7F for the Gate Array, $F4/$F6/$F7
// for the 8255 PPI's port A/port C/control register.
//
// Interrupts: the firmware's 300Hz interrupt handler rewrites the Gate Array's mode/ROM
// register from its own copy in C' on every interrupt, its frame-flyback event rewrites every
// ink, and its keyboard scan drives the same PPI/PSG bus this runtime uses. Every function here
// that touches an I/O port therefore executes `DI` first and never re-enables interrupts: after
// the first such call the firmware no longer runs. cpc_cls() and the pixel functions only
// write memory and leave interrupts alone.
//
// Screen: the bitmap is $C000-$FFFF; each character row's 8 scanlines are $800 bytes apart and
// each scanline is 80 bytes. This backend's hardware stack starts at a fixed $FF00 (see
// docs/known-bugs.md), inside that bitmap, so cpc_cls() and the pixel functions only touch
// $C000-$FDFF (scanlines 0-151); a pixel call with y >= 152 does nothing. The bytes from $FE00
// up are left alone. Pixel bit layouts (Firmware Manual SOFT968 section 6.4):
//  - mode 2 (640x200, 2 pens): 8 pixels per byte, leftmost in bit 7.
//  - mode 1 (320x200, 4 pens): 4 pixels per byte; pixel p (0 = leftmost) keeps pen bit 0 in
//    byte bit 7-p and pen bit 1 in byte bit 3-p.
//  - mode 0 (160x200, 16 pens): 2 pixels per byte; pixel p keeps pen bits 0/1/2/3 in byte bits
//    7-p/3-p/5-p/1-p.
//
// Not covered: disk access (needs AMSDOS's firmware calls), the CRTC, and timed sound playback
// (a tune needs register updates at precise intervals this codegen can't promise).

// --- Gate Array (port $7F) ----------------------------------------------

// Sets pen 0-15, or the border (pen 16), to hardware color 0-31.
void cpc_set_pen(unsigned char pen, unsigned char color);
// Selects screen mode 0, 1 or 2 and pages out both ROMs, so $0000-$3FFF and $C000-$FFFF read
// as RAM (the screen bitmap and the stack live there).
void cpc_set_mode(unsigned char mode);

// --- Screen bitmap ($C000-$FDFF) ----------------------------------------

#define CPC_SCREEN_BASE 49152u        // $C000
#define CPC_SCREEN_SAFE_BYTES 15872u  // $FE00 - $C000
#define CPC_SCREEN_SAFE_LINES 152

// Zeroes $C000-$FDFF (pen 0 in every mode).
void cpc_cls();
// Mode 2: sets (`on` != 0) or clears pixel (x, y), x < 640.
void cpc_set_pixel(unsigned int x, unsigned char y, unsigned char on);
// Mode 1: sets pixel (x, y), x < 320, to pen 0-3.
void cpc_set_pixel_mode1(unsigned int x, unsigned char y, unsigned char pen);
// Mode 0: sets pixel (x, y), x < 160, to pen 0-15.
void cpc_set_pixel_mode0(unsigned char x, unsigned char y, unsigned char pen);

// --- Keyboard (PSG port A via the PPI) ------------------------------------

// Firmware key numbers (line * 8 + bit), as KM TEST KEY uses them.
#define CPC_KEY_CURSOR_UP 0
#define CPC_KEY_CURSOR_RIGHT 1
#define CPC_KEY_CURSOR_DOWN 2
#define CPC_KEY_CURSOR_LEFT 8
#define CPC_KEY_COPY 9
#define CPC_KEY_RETURN 18
#define CPC_KEY_SHIFT 21
#define CPC_KEY_CONTROL 23
#define CPC_KEY_SPACE 47
#define CPC_KEY_ESC 66
#define CPC_KEY_TAB 68
#define CPC_KEY_CAPS_LOCK 70
#define CPC_KEY_DEL 79
#define CPC_KEY_JOY0_UP 72
#define CPC_KEY_JOY0_DOWN 73
#define CPC_KEY_JOY0_LEFT 74
#define CPC_KEY_JOY0_RIGHT 75
#define CPC_KEY_JOY0_FIRE2 76
#define CPC_KEY_JOY0_FIRE1 77

// Reads keyboard matrix line 0-9; bit n is 1 while key (line * 8 + n) is held. Lines 10-15
// return 0.
unsigned char cpc_key_row(unsigned char line);
// Returns 1 while firmware key number `key` (0-79) is held, else 0.
unsigned char cpc_key_pressed(unsigned char key);

// --- Sound (AY-3-8912 PSG via the PPI, 1MHz clock) -----------------------

// Writes `value` into PSG register `reg` (0-13). Register 7's bits 6-7 are always written as 0
// so the PSG's I/O port stays an input; the keyboard is read through it.
void cpc_psg_write(unsigned char reg, unsigned char value);
// Returns the 12-bit tone period for `hz` (62500 / hz, clamped to 1-4095).
unsigned int cpc_psg_tone_period(unsigned int hz);
// Sets channel 0-2's (A-C) tone period.
void cpc_psg_tone(unsigned char channel, unsigned int period);
// Sets channel 0-2's volume, 0-15.
void cpc_psg_volume(unsigned char channel, unsigned char volume);
// Sets the noise period, 0-31.
void cpc_psg_noise(unsigned char period);
// Enables tone/noise per channel: bit n of `tone`/`noise` turns channel n's tone/noise on.
void cpc_psg_mixer(unsigned char tone, unsigned char noise);

#endif
