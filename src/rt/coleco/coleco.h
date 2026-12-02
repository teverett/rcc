#ifndef RCC_RT_COLECO_H
#define RCC_RT_COLECO_H

// ColecoVision runtime library for rcc's Z80 backend (--target=z80-coleco).
//
// Four objects, linked as needed: coleco.lib (port primitives, VDP register/VRAM access, the
// display switch and name-table text), and coleco_video.lib (colors, patterns, sprites, Graphics
// Mode II bitmap plotting), coleco_input.lib (decoded joystick/keypad reads) and coleco_sound.lib
// (SN76489 tone/noise/volume), each of which also needs coleco.lib.
//
// All of the hardware here - the TMS9928A VDP, the two controller ports and the SN76489 sound
// chip - is port-mapped, reached only through the Z80's own IN/OUT. A C expression can't name a
// port, so every primitive stages its byte through a RAM global (`rt_a`) next to an
// `asm { in ... }`/`asm { out ... }` block. Port decoding looks at A0-A7 only: the VDP answers on
// $A0-$BF (data at even, control/status at odd addresses; $BE/$BF here), keypad mode is selected
// by writing $80-$9F, joystick mode by writing $C0-$DF, the sound chip takes writes at $E0-$FF
// ($FF here), and controllers 1 and 2 are read at $FC and $FF.
//
// Boot state. The cartridge header (src/codegen/z80/Z80ColecoEntry.h) starts with the test bytes
// $AA,$55, so the BIOS shows its logo screen before starting the program. Per the BIOS listing
// (ColecoVision Coding Guide, "OS 7' Listing": DISPLAY_LOGO, MODE_1_, LOAD_ASCII_), that leaves
// the VDP in Graphics Mode I with the pattern generator table at $0000, the name table at $1800,
// the sprite attribute table at $1B00, the color table at $2000 and the sprite generator table at
// $3800, and the BIOS font loaded so that tiles $20-$7C match their ASCII codes (lowercase
// letters are small capitals). It also leaves the name table holding the logo screen, the
// display blanked and the backdrop black, so a program calls coleco_vdp_init_text_mode() (or at
// least coleco_display_on()) before anything it writes is visible. coleco_vdp_init_text_mode()
// sets the same layout itself, but can't load a font: the font lives in the BIOS ROM.
//
// VDP register meanings follow the TMS9918A/9928A data sheet: R0 bit 1 selects Graphics Mode II;
// R1 bit 7 selects 16KB VRAM, bit 6 enables the display, bit 5 the frame interrupt (an NMI on the
// ColecoVision - this library never enables it), bit 1 16x16 sprites and bit 0 doubled sprites;
// R2-R6 hold the table base addresses; R7's low nibble is the backdrop color.

// --- Colors (TMS9928A palette) ---------------------------------------------------------

#define COLECO_TRANSPARENT 0
#define COLECO_BLACK 1
#define COLECO_MEDIUM_GREEN 2
#define COLECO_LIGHT_GREEN 3
#define COLECO_DARK_BLUE 4
#define COLECO_LIGHT_BLUE 5
#define COLECO_DARK_RED 6
#define COLECO_CYAN 7
#define COLECO_MEDIUM_RED 8
#define COLECO_LIGHT_RED 9
#define COLECO_DARK_YELLOW 10
#define COLECO_LIGHT_YELLOW 11
#define COLECO_DARK_GREEN 12
#define COLECO_MAGENTA 13
#define COLECO_GRAY 14
#define COLECO_WHITE 15

// --- VRAM layout set by the BIOS and by coleco_vdp_init_text_mode() -------------------------

#define COLECO_PATTERN_TABLE 0         // $0000
#define COLECO_NAME_TABLE_BASE 6144    // $1800
#define COLECO_SPRITE_ATTR_TABLE 6912  // $1B00
#define COLECO_COLOR_TABLE 8192        // $2000
#define COLECO_SPRITE_PATTERN_TABLE 14336  // $3800
#define COLECO_COLS 32
#define COLECO_ROWS 24

// VDP status register bits (coleco_in_vdp_ctrl()): end of frame, a fifth sprite on one line,
// and two sprites' pixels overlapping. The low five bits number the fifth sprite.
#define COLECO_VDP_FRAME 128
#define COLECO_VDP_FIFTH_SPRITE 64
#define COLECO_VDP_COLLISION 32

// --- coleco.lib: port primitives ----------------------------------------------------------

// One byte to/from the VDP data port ($BE), at the VDP's auto-incrementing address.
void coleco_out_vdp_data(unsigned char value);
unsigned char coleco_in_vdp_data();
// One byte to the VDP control port ($BF): half of a register write or an address set.
void coleco_out_vdp_ctrl(unsigned char value);
// Reads the VDP status register ($BF), which clears its top three bits.
unsigned char coleco_in_vdp_ctrl();
// Puts both controller ports in keypad mode (keypad + right fire button) or joystick mode
// (directions + left fire button).
void coleco_out_ctrl_keypad_mode();
void coleco_out_ctrl_joystick_mode();
// Controller 1's ($FC) and controller 2's ($FF) raw byte, in whichever mode was selected last.
unsigned char coleco_in_ctrl1();
unsigned char coleco_in_ctrl2();
// One byte to the SN76489 ($FF); coleco_sound.lib builds these bytes.
void coleco_out_sound(unsigned char value);

// --- coleco.lib: VDP registers and VRAM -------------------------------------------------------

// Sets VDP register `reg` (0-7). Register 1 is better changed through coleco_vdp_set_reg1().
void coleco_vdp_write_reg(unsigned char reg, unsigned char value);
// Sets the VDP's address for following writes or reads; it auto-increments after each byte.
void coleco_vdp_set_write_address(unsigned int addr);
void coleco_vdp_set_read_address(unsigned int addr);
void coleco_vdp_write_byte(unsigned char value);
unsigned char coleco_vdp_read_byte();
// Copies `count` bytes from `src` to VRAM at `addr`, or reads them from VRAM into `dst`.
void coleco_vdp_write(unsigned int addr, unsigned char *src, unsigned int count);
void coleco_vdp_read(unsigned int addr, unsigned char *dst, unsigned int count);
// Fills `count` bytes of VRAM at `addr` with `value`.
void coleco_vdp_fill(unsigned int addr, unsigned char value, unsigned int count);
// Writes register 1 as `flags` (bits 0-6) with the 16KB bit always set, and remembers it so
// coleco_display_on()/coleco_display_off() and coleco_sprite_size() change only their own bits.
void coleco_vdp_set_reg1(unsigned char flags);
unsigned char coleco_vdp_reg1();
// Enables or blanks the display (register 1 bit 6).
void coleco_display_on();
void coleco_display_off();
// Sets the backdrop (border) color, register 7's low nibble.
void coleco_set_backdrop(unsigned char color);
// Busy-waits for the next end-of-frame flag in the status register.
void coleco_vdp_wait_frame();

// Sets Graphics Mode I with the BIOS's own table layout (see the VRAM layout above), colors
// every tile white on transparent over a black backdrop, and enables the display. Sprites and
// the name table are left as they were.
void coleco_vdp_init_text_mode();

// --- coleco.lib: name-table text ----------------------------------------------------------

// Fills the 32x24 name table with spaces (tile $20).
void coleco_cls();
// Writes one character at (row, col), 0-based.
void coleco_putc(unsigned char row, unsigned char col, char c);
// Writes a NUL-terminated string from (row, col) rightward, without wrapping.
void coleco_puts(unsigned char row, unsigned char col, char *s);

// --- coleco.lib: raw controllers ----------------------------------------------------------

// Selects joystick mode and returns controller 1's (player 0) or 2's raw, active-low byte.
unsigned char coleco_controller_read(unsigned char player);

// --- coleco_video.lib: colors and patterns ------------------------------------------------------

// Graphics Mode I: sets the colors of tiles group*8 to group*8+7 (group 0-31), foreground for set
// pattern bits and background for clear ones (COLECO_TRANSPARENT shows the backdrop).
void coleco_set_tile_colors(unsigned char group, unsigned char fg, unsigned char bg);
// Graphics Mode I: replaces tile `tile`'s 8 pattern bytes, top row first, bit 7 leftmost.
void coleco_set_tile_pattern(unsigned char tile, unsigned char *rows);

// --- coleco_video.lib: sprites ----------------------------------------------------------------

#define COLECO_SPRITES 32
// A sprite's Y of 208 ends the sprite list: it and every later sprite are not drawn.
#define COLECO_SPRITE_END_Y 208
// Added to a sprite's color, shifts it 32 pixels left so it can enter from the left edge.
#define COLECO_SPRITE_EARLY_CLOCK 128

// Sets sprite `n` (0-31): it is drawn with its top-left pixel at column x and line y + 1, using
// sprite pattern `pattern` (a multiple of 4 for 16x16 sprites) in `color`.
void coleco_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern,
                       unsigned char color);
// Moves sprite `n` without changing its pattern or color.
void coleco_sprite_move(unsigned char n, unsigned char x, unsigned char y);
// Ends the sprite list at sprite `n`, hiding it and every sprite after it.
void coleco_sprite_end(unsigned char n);
// Copies `count` bytes to the sprite generator table from 8-byte pattern `pattern` onward (8
// bytes per 8x8 pattern, 32 per 16x16 one: its four 8x8 quarters in the order top-left,
// bottom-left, top-right, bottom-right).
void coleco_sprite_pattern(unsigned char pattern, unsigned char *rows, unsigned int count);
// Selects 16x16 sprites when `large` is nonzero (8x8 otherwise) and doubles every sprite pixel
// when `magnify` is nonzero.
void coleco_sprite_size(unsigned char large, unsigned char magnify);

// --- coleco_video.lib: Graphics Mode II bitmap ------------------------------------------------

#define COLECO_BITMAP_WIDTH 256
#define COLECO_BITMAP_HEIGHT 192

// Switches to Graphics Mode II as a 256x192 bitmap: the name table holds tiles 0-255 in each
// third of the screen, every pixel is cleared, every 8-pixel row is colored fg on bg, and the
// display is enabled. Uses the same table addresses as Graphics Mode I, so the BIOS font is
// overwritten.
void coleco_vdp_init_bitmap_mode(unsigned char fg, unsigned char bg);
// Sets the pixel at (x, y), 0-191 down, and gives its 8-pixel row the foreground color `color`
// (the hardware has one foreground and one background color per 8x1 pixel row).
void coleco_plot(unsigned char x, unsigned char y, unsigned char color);
// Clears the pixel at (x, y) to the background color.
void coleco_unplot(unsigned char x, unsigned char y);
// Nonzero if the pixel at (x, y) is set.
unsigned char coleco_point(unsigned char x, unsigned char y);

// --- coleco_input.lib: decoded controllers ------------------------------------------------------

#define COLECO_UP 1
#define COLECO_RIGHT 2
#define COLECO_DOWN 4
#define COLECO_LEFT 8
#define COLECO_FIRE 64

#define COLECO_KEY_STAR 10
#define COLECO_KEY_POUND 11
#define COLECO_KEY_NONE 255

// Player 0's or 1's joystick: COLECO_UP/RIGHT/DOWN/LEFT/FIRE (left fire button) bits, set while
// held. Leaves the controllers in joystick mode.
unsigned char coleco_joystick(unsigned char player);
// The keypad key held: 0-9, COLECO_KEY_STAR, COLECO_KEY_POUND, or COLECO_KEY_NONE (also returned
// when the keypad reads a combination of keys that isn't one key). Leaves joystick mode selected.
unsigned char coleco_keypad(unsigned char player);
// Nonzero while the right fire button is held. Leaves joystick mode selected.
unsigned char coleco_fire2(unsigned char player);

// --- coleco_sound.lib: SN76489 ----------------------------------------------------------------

// Channels 0-2 are the tone generators, 3 the noise generator.
#define COLECO_NOISE_CHANNEL 3
// Attenuation 0 is loudest, each step 2dB quieter, COLECO_SOUND_OFF silent.
#define COLECO_SOUND_OFF 15
// Noise shift rates: the 3.58MHz clock divided by 512, 1024 or 2048, or tone channel 2's rate.
#define COLECO_NOISE_FAST 0
#define COLECO_NOISE_MEDIUM 1
#define COLECO_NOISE_SLOW 2
#define COLECO_NOISE_TONE2 3

// Sets tone channel `channel` (0-2) to the 10-bit period `period`; the tone is
// 3579545 / (32 * period) Hz.
void coleco_sound_tone(unsigned char channel, unsigned int period);
// The period closest to `hz`, limited to 1-1023 (so `hz` below 110 gives the lowest tone).
unsigned int coleco_sound_period(unsigned int hz);
// Sets channel `channel`'s (0-3) attenuation.
void coleco_sound_volume(unsigned char channel, unsigned char attenuation);
// Sets the noise generator: white noise when `white` is nonzero, periodic otherwise, at shift
// rate `rate` (COLECO_NOISE_*).
void coleco_sound_noise(unsigned char white, unsigned char rate);
// Silences all four channels.
void coleco_sound_off();

#endif
