#ifndef RCC_RT_GAMEGEAR_H
#define RCC_RT_GAMEGEAR_H

// Sega Game Gear runtime for rcc's `--target=z80-gamegear` (linked with `--format=gg` - see
// src/fileformat/smsrom/SmsRomFormat.h). The program runs from cartridge ROM at $0000 and keeps
// its globals in the console's 8KB of RAM at $C000 (see src/codegen/z80/Z80SegaEntry.h).
//
// Port map, VDP register-write/address-set sequences, and controller ports are the Master System's
// own (src/rt/sms/sms.c); this file duplicates them rather than share, the same "each machine gets
// its own runtime" precedent src/rt/vic20/ and src/rt/c64/ set. Sources:
//   - VDP (315-5246 family, Mode 4): Charles MacDonald, "Sega Master System VDP documentation"
//     (msvdp-20021112.txt, SMS Power!): control-port codes 0-3 (VRAM read/VRAM write/register
//     write/CRAM write), registers 0-10, the Mode 4 name table entry ---pcvhnnnnnnnnn, 32-byte
//     4-bitplane patterns, the sprite attribute table (Y bytes at +$00-$3F, $D0 ends the list,
//     X/pattern pairs at +$80), status bit 7 (frame interrupt pending, cleared by reading the
//     control port), the Game Gear's 32-entry CRAM of ----BBBBGGGGRRRR words written through a
//     latch on even addresses, and the V/H counters at ports $7E/$7F.
//   - Controllers: SMS Power!, "Peripheral ports": port $DC bits 0-5 are up/down/left/right/
//     button 1 (TL)/button 2 (TR), active low. Start is bit 7 of port $00 (active low), and bit 6
//     of port $00 is 0 on a Japanese console (SMS Power!, "Region detection").
//   - Sound: SMS Power!, "SN76489": latch byte 1cctdddd, tone data byte 00dddddd carrying the
//     period's upper 6 bits, attenuation 0 (loudest) to 15 (silent), noise register bit 2 white
//     (1) or periodic (0) and bits 1-0 the shift rate, frequency = clock / (32 * period); and the
//     Game Gear stereo register at port $06 (bits 0-3 send channels 0-3 to the right, bits 4-7 to
//     the left; headphone output only).
//
// The console has no BIOS font, so there is no text output here: a program loads its own tile
// patterns. The Game Gear's LCD shows a 160x144 window of the VDP's 256x192 screen.
// The interrupt handlers in the entry sequence only acknowledge the VDP and return, so frame
// timing is done by polling (gg_vdp_wait_vblank()).

// --- VDP (315-5246 family, Mode 4) -------------------------------------------

// VRAM layout gg_vdp_init() sets up.
#define GG_PATTERN_BASE 0
#define GG_NAME_TABLE 14336        // $3800, 32x28 two-byte entries
#define GG_SPRITE_TABLE 16128      // $3F00
#define GG_SPRITE_END_Y 208        // $D0

// Name table entry flags, ORed with a 9-bit pattern index.
#define GG_TILE_HFLIP 512
#define GG_TILE_VFLIP 1024
#define GG_TILE_PALETTE1 2048      // use CRAM entries 16-31 instead of 0-15
#define GG_TILE_PRIORITY 4096      // draw in front of sprites

#define GG_STATUS_VBLANK 128
#define GG_STATUS_SPRITE_OVERFLOW 64
#define GG_STATUS_SPRITE_COLLISION 32

void gg_vdp_write_byte(unsigned char value);
unsigned char gg_vdp_read_byte();
void gg_vdp_out_ctrl(unsigned char value);
unsigned char gg_vdp_in_ctrl();
// Writes VDP register `reg` (0-10) and remembers the value, which gg_vdp_reg() returns.
void gg_vdp_write_reg(unsigned char reg, unsigned char value);
unsigned char gg_vdp_reg(unsigned char reg);
void gg_vdp_set_write_address(unsigned int addr);
void gg_vdp_set_read_address(unsigned int addr);
// Points the data port at CRAM byte `addr` (0-63).
void gg_vdp_set_cram_address(unsigned char addr);

void gg_vdp_write(unsigned int addr, unsigned char *data, unsigned int count);
void gg_vdp_fill(unsigned int addr, unsigned char value, unsigned int count);

// Mode 4 with the VRAM layout above, all VRAM and CRAM zeroed, no sprites, scroll 0, display on.
void gg_vdp_init();
void gg_vdp_display(unsigned char on);
// Sprites 8x16 (`tall`) and/or doubled in size (`zoom`).
void gg_vdp_sprite_size(unsigned char tall, unsigned char zoom);
void gg_vdp_set_scroll(unsigned char x, unsigned char y);
// Backdrop colour: CRAM entry 16 + `index`.
void gg_vdp_set_backdrop(unsigned char index);

// A 12-bit ----BBBBGGGGRRRR colour from 4-bit components.
unsigned int gg_rgb(unsigned char r, unsigned char g, unsigned char b);
// Sets CRAM entry `index` (0-31; 0-15 background, 16-31 sprites and the backdrop).
void gg_vdp_set_color(unsigned char index, unsigned int color);

// Writes pattern `tile` (0-511) from 32 bytes: 8 rows of 4 bitplane bytes each.
void gg_vdp_set_tile_pattern(unsigned int tile, unsigned char *rows);
// Writes name table entry (`col`, `row`) (0-31, 0-27): a pattern index ORed with GG_TILE_* flags.
void gg_vdp_set_tile(unsigned char col, unsigned char row, unsigned int entry);

// Sprite `n` (0-63) at (`x`, `y`) using pattern `pattern` (from GG_PATTERN_BASE). The VDP draws
// it from line y+1.
void gg_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern);
// Ends the sprite list at `n`: sprites n and above are not drawn.
void gg_sprite_end(unsigned char n);

// The VDP status register; reading it clears the frame-interrupt flag.
unsigned char gg_vdp_status();
// Waits for the next frame interrupt flag (start of vertical blank).
void gg_vdp_wait_vblank();
void gg_wait_frames(unsigned int frames);
unsigned char gg_vdp_vcount();
unsigned char gg_vdp_hcount();

// --- Controllers and system ----------------------------------------------------

#define GG_UP 1
#define GG_DOWN 2
#define GG_LEFT 4
#define GG_RIGHT 8
#define GG_BUTTON1 16
#define GG_BUTTON2 32
#define GG_START 128

unsigned char gg_in_ctrl_a();
unsigned char gg_in_ctrl_b();
// The raw port $00 byte: bit 7 Start (0 = pressed), bit 6 region (0 = Japanese console).
unsigned char gg_in_start();
// The pressed buttons as GG_* bits (1 = pressed).
unsigned char gg_read_buttons();
unsigned char gg_is_japanese();

// --- Sound (SN76489) -----------------------------------------------------------

#define GG_NOISE_PERIODIC 0
#define GG_NOISE_WHITE 4
#define GG_NOISE_RATE_TONE2 3      // shift rate follows tone channel 2's period

// One byte straight to the SN76489's write port ($7F).
void gg_out_sound(unsigned char value);
// Tone channel `channel` (0-2) to the 10-bit `period`.
void gg_sound_tone(unsigned char channel, unsigned int period);
// The tone period for `hz` with the 3579545 Hz clock: 3579545 / (32 * hz), at most 1023.
unsigned int gg_sound_period(unsigned int hz);
// Channel `channel` (0-3, 3 = noise) to `attenuation` (0 loudest, 15 silent).
void gg_sound_volume(unsigned char channel, unsigned char attenuation);
// Noise channel: GG_NOISE_PERIODIC or GG_NOISE_WHITE, plus a shift rate 0-2 or GG_NOISE_RATE_TONE2.
void gg_sound_noise(unsigned char type, unsigned char rate);
// All four channels to attenuation 15.
void gg_sound_off();
// Stereo register ($06): bits 0-3 send channels 0-3 to the right, bits 4-7 to the left.
void gg_sound_stereo(unsigned char mask);

#endif
