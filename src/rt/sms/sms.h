#ifndef RCC_RT_SMS_H
#define RCC_RT_SMS_H

// Sega Master System runtime for rcc's `--target=z80-sms` (linked with `--format=sms` - see
// src/fileformat/smsrom/SmsRomFormat.h). The program runs from cartridge ROM at $0000 and keeps
// its globals in the console's 8KB of RAM at $C000 (see src/codegen/z80/Z80SegaEntry.h).
//
// Every piece of hardware here is port-mapped; a byte goes through the global `rt_a` because an
// `asm { }` block can't address a local or parameter. Sources:
//   - VDP (315-5124/315-5246, Mode 4): Charles MacDonald, "Sega Master System VDP documentation"
//     (msvdp-20021112.txt, SMS Power!): control-port codes 0-3 (VRAM read/VRAM write/register
//     write/CRAM write), registers 0-10, the Mode 4 name table entry ---pcvhnnnnnnnnn, 32-byte
//     4-bitplane patterns, the sprite attribute table (Y bytes at +$00-$3F, $D0 ends the list,
//     X/pattern pairs at +$80), status bit 7 (frame interrupt pending, cleared by reading the
//     control port), register 0 bit 5 (blank the leftmost 8 pixels), and the V/H counters at
//     ports $7E/$7F. SMS Power!, "Palette": 32 CRAM entries of one %00BBGGRR byte each, written
//     directly through the data port.
//   - Controllers and system: SMS Power!, "Peripheral ports": port $DC bits 0-5 are joypad 1's
//     up/down/left/right/button 1 (TL)/button 2 (TR) and bits 6-7 joypad 2's up/down; port $DD
//     bits 0-3 are joypad 2's left/right/TL/TR and bit 4 the Reset button; all active low. Port
//     $3F sets the TH lines' direction and output level, which SMS Power!, "Region detection"
//     uses to tell a Japanese console (TH reads back 0) from an export one. SMS Power!, "Pause
//     button": Pause raises the Z80's NMI, whose handler at $0066 counts presses.
//   - Sound: SMS Power!, "SN76489": latch byte 1cctdddd, tone data byte 00dddddd carrying the
//     period's upper 6 bits, attenuation 0 (loudest) to 15 (silent), noise register bit 2 white
//     (1) or periodic (0) and bits 1-0 the shift rate, frequency = clock / (32 * period).
//
// The console has no BIOS font, so there is no text output here: a program loads its own tile
// patterns. The IM 1 handler in the entry sequence only acknowledges the VDP and returns, so frame
// timing is done by polling (sms_vdp_wait_vblank()).

// --- VDP (315-5124/315-5246, Mode 4) -----------------------------------------

// VRAM layout sms_vdp_init() sets up.
#define SMS_PATTERN_BASE 0
#define SMS_NAME_TABLE 14336        // $3800, 32x28 two-byte entries
#define SMS_SPRITE_TABLE 16128      // $3F00
#define SMS_SPRITE_END_Y 208        // $D0

// Name table entry flags, ORed with a 9-bit pattern index.
#define SMS_TILE_HFLIP 512
#define SMS_TILE_VFLIP 1024
#define SMS_TILE_PALETTE1 2048      // use CRAM entries 16-31 instead of 0-15
#define SMS_TILE_PRIORITY 4096      // draw in front of sprites

#define SMS_STATUS_VBLANK 128
#define SMS_STATUS_SPRITE_OVERFLOW 64
#define SMS_STATUS_SPRITE_COLLISION 32

void sms_vdp_write_byte(unsigned char value);
unsigned char sms_vdp_read_byte();
void sms_vdp_out_ctrl(unsigned char value);
unsigned char sms_vdp_in_ctrl();
// Writes VDP register `reg` (0-10) and remembers the value, which sms_vdp_reg() returns.
void sms_vdp_write_reg(unsigned char reg, unsigned char value);
unsigned char sms_vdp_reg(unsigned char reg);
void sms_vdp_set_write_address(unsigned int addr);
void sms_vdp_set_read_address(unsigned int addr);
// Points the data port at CRAM entry `index` (0-31).
void sms_vdp_set_cram_address(unsigned char index);

void sms_vdp_write(unsigned int addr, unsigned char *data, unsigned int count);
void sms_vdp_fill(unsigned int addr, unsigned char value, unsigned int count);

// Mode 4 with the VRAM layout above, all VRAM and CRAM zeroed, no sprites, scroll 0, display on.
void sms_vdp_init();
void sms_vdp_display(unsigned char on);
// Sprites 8x16 (`tall`) and/or doubled in size (`zoom`).
void sms_vdp_sprite_size(unsigned char tall, unsigned char zoom);
void sms_vdp_set_scroll(unsigned char x, unsigned char y);
// Blanks the leftmost 8 pixels with the backdrop colour (register 0 bit 5).
void sms_vdp_blank_left_column(unsigned char on);
// Backdrop colour: CRAM entry 16 + `index`.
void sms_vdp_set_backdrop(unsigned char index);

// A %00BBGGRR colour from 2-bit components.
unsigned char sms_rgb(unsigned char r, unsigned char g, unsigned char b);
// Sets CRAM entry `index` (0-31; 0-15 background, 16-31 sprites and the backdrop).
void sms_vdp_set_color(unsigned char index, unsigned char color);

// Writes pattern `tile` (0-511) from 32 bytes: 8 rows of 4 bitplane bytes each.
void sms_vdp_set_tile_pattern(unsigned int tile, unsigned char *rows);
// Writes name table entry (`col`, `row`) (0-31, 0-27): a pattern index ORed with SMS_TILE_* flags.
void sms_vdp_set_tile(unsigned char col, unsigned char row, unsigned int entry);

// Sprite `n` (0-63) at (`x`, `y`) using pattern `pattern` (from SMS_PATTERN_BASE). The VDP draws
// it from line y+1.
void sms_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern);
// Ends the sprite list at `n`: sprites n and above are not drawn.
void sms_sprite_end(unsigned char n);

// The VDP status register; reading it clears the frame-interrupt flag.
unsigned char sms_vdp_status();
// Waits for the next frame interrupt flag (start of vertical blank).
void sms_vdp_wait_vblank();
void sms_wait_frames(unsigned int frames);
unsigned char sms_vdp_vcount();
unsigned char sms_vdp_hcount();

// --- Controllers and system ----------------------------------------------------

#define SMS_UP 1
#define SMS_DOWN 2
#define SMS_LEFT 4
#define SMS_RIGHT 8
#define SMS_BUTTON1 16
#define SMS_BUTTON2 32

// The raw port $DC byte: joypad 1 in bits 0-5, joypad 2's up/down in bits 6-7 (0 = pressed).
unsigned char sms_in_ctrl_a();
// The raw port $DD byte: joypad 2's left/right/TL/TR in bits 0-3, Reset in bit 4, the TH lines in
// bits 6-7 (0 = pressed).
unsigned char sms_in_ctrl_b();
// Joypad 1's pressed buttons as SMS_* bits (1 = pressed).
unsigned char sms_read_buttons();
// Joypad 2's pressed buttons as SMS_* bits (1 = pressed).
unsigned char sms_read_buttons2();
// 1 while the Reset button is held.
unsigned char sms_reset_pressed();
// 1 if Pause was pressed since the previous call (or since start-up), else 0.
unsigned char sms_pause_pressed();
// Writes the I/O control port ($3F): bits 0-3 the TR/TH directions (1 = input), bits 4-7 their
// output levels.
void sms_io_control(unsigned char value);
// 1 on a Japanese console, 0 on an export one; leaves both ports' lines as inputs.
unsigned char sms_is_japanese();

// --- Sound (SN76489) -----------------------------------------------------------

#define SMS_NOISE_PERIODIC 0
#define SMS_NOISE_WHITE 4
#define SMS_NOISE_RATE_TONE2 3      // shift rate follows tone channel 2's period

// One byte straight to the SN76489's write port ($7F).
void sms_out_sound(unsigned char value);
// Tone channel `channel` (0-2) to the 10-bit `period`.
void sms_sound_tone(unsigned char channel, unsigned int period);
// The tone period for `hz` with the NTSC console's 3579545 Hz clock: 3579545 / (32 * hz), at most
// 1023 (a PAL console runs at 3546893 Hz, about 1% lower in pitch).
unsigned int sms_sound_period(unsigned int hz);
// Channel `channel` (0-3, 3 = noise) to `attenuation` (0 loudest, 15 silent).
void sms_sound_volume(unsigned char channel, unsigned char attenuation);
// Noise channel: SMS_NOISE_PERIODIC or SMS_NOISE_WHITE, plus a shift rate 0-2 or SMS_NOISE_RATE_TONE2.
void sms_sound_noise(unsigned char type, unsigned char rate);
// All four channels to attenuation 15.
void sms_sound_off();

#endif
