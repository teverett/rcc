#ifndef RCC_RT_TI994A_H
#define RCC_RT_TI994A_H

// TI-99/4A runtime library for rcc's TMS9900 backend (--target=tms9900).
//
// Six objects, linked as needed: ti994a.lib (VDP port primitives, VRAM access, display modes
// and name-table text) with ti994a_font.lib (the font its text modes load); ti994a_video.lib
// (tile colors and patterns, sprites), ti994a_bitmap.lib (Graphics Mode II bitmap and
// Multicolor plotting) and ti994a_sound.lib (the sound chip), which each also need ti994a.lib;
// and ti994a_cru.lib (CRU bit access, keyboard, joysticks, cassette lines and the TMS9901
// timer), which stands alone.
//
// Memory. The program runs from the 32K memory expansion: TMS9900Codegen.h's code base ($2000)
// and stack ($F000) lie in its low 8K ($2000-$3FFF) and high 24K ($A000-$FFFF), and the
// workspace registers sit in the console's scratchpad RAM at $8300.
//
// Two different hardware interfaces. The TMS9918A VDP and the sound chip are memory-mapped:
// VDP read data $8800, read status $8802, write data $8C00, write address/register $8C02, and the
// write-only sound port $8400. Only the high byte of the 16-bit bus reaches these 8-bit
// devices, which is where the TMS9900 puts a byte operand at an even address, so plain C
// pointer stores and loads reach them. The keyboard, joysticks, cassette lines and timer belong
// to the console's TMS9901, reached only through the TMS9900's CRU instructions: SBO/SBZ/TB
// address bit (R12 / 2) + displacement. ti994a_cru.lib stages R12 through a RAM global next to
// an `asm { }` block, one bit at a time. CRU bit assignments follow MAME's TI-99/4A driver
// (src/mame/ti/ti99_4x.cpp) and the Ninerpedia "TI-99/4A CRU definitions" table:
//   bit 0        TMS9901 mode: 0 interrupt mode (inputs readable), 1 clock mode
//   bits 1-14    in clock mode: the 14-bit timer (write loads and restarts it, read samples it)
//   bits 3-10    INT3-INT10: keyboard/joystick rows of the selected column, 0 while held
//   bits 18-20   P2-P4: keyboard column select (columns 0-5 keys, 6 joystick 1, 7 joystick 2)
//   bit 21       P5: 0 makes INT7 read the Alpha Lock key instead of the matrix
//   bits 22-23   P6/P7: cassette 1 / cassette 2 motor, 1 = on
//   bit 24       P8: cassette audio gate
//   bit 25       P9: tape output level
//   bit 27       tape input level (the TMS9901's INT11/P11 pin in MAME's driver; Ninerpedia's
//                table lists tape input at bit 26, which MAME doesn't wire)
//
// Boot state. rcc's own _start is the entry point, not a cartridge header run by the console's
// GPL interpreter, so the VDP may be in any mode: call one of the ti_vdp_init_*_mode() functions
// before drawing. The program never enables interrupts itself; ti_interrupts_off() makes sure
// the console's interrupt routine (which reads the VDP status register) can't run.
//
// VDP register meanings follow the TMS9918A data sheet: R0 bit 1 selects Graphics Mode II; R1
// bit 7 selects 16KB VRAM, bit 6 enables the display, bit 5 the frame interrupt (never enabled
// here), bit 4 Text mode, bit 3 Multicolor mode, bit 1 16x16 sprites and bit 0 doubled sprites;
// R2-R6 hold the table base addresses; R7 holds the text-mode foreground color (high nibble)
// and the backdrop color (low nibble).
//
// Font. The console's own character patterns live in console GROM, at addresses that differ
// between GROM revisions, so ti994a_font.lib carries its own 8x8 font for ASCII 32-126 (Daniel
// Hepper's public-domain font8x8_basic, from the IBM VGA font) and the text-mode setup loads it
// into the pattern table, so tile n draws ASCII character n.

// --- Colors (TMS9918A palette) ---------------------------------------------------------

#define TI_TRANSPARENT 0
#define TI_BLACK 1
#define TI_MEDIUM_GREEN 2
#define TI_LIGHT_GREEN 3
#define TI_DARK_BLUE 4
#define TI_LIGHT_BLUE 5
#define TI_DARK_RED 6
#define TI_CYAN 7
#define TI_MEDIUM_RED 8
#define TI_LIGHT_RED 9
#define TI_DARK_YELLOW 10
#define TI_LIGHT_YELLOW 11
#define TI_DARK_GREEN 12
#define TI_MAGENTA 13
#define TI_GRAY 14
#define TI_WHITE 15

// --- VRAM layout used by every ti_vdp_init_*_mode() ----------------------------------------

#define TI_PATTERN_TABLE 0             // $0000
#define TI_NAME_TABLE_BASE 6144u       // $1800
#define TI_SPRITE_ATTR_TABLE 6912      // $1B00
#define TI_COLOR_TABLE 8192            // $2000
#define TI_SPRITE_PATTERN_TABLE 14336  // $3800
#define TI_COLS 32
#define TI_TEXT40_COLS 40
#define TI_ROWS 24

// VDP status register bits (ti_vdp_read_status()): end of frame, a fifth sprite on one line,
// and two sprites' pixels overlapping. The low five bits number the fifth sprite.
#define TI_VDP_FRAME 128
#define TI_VDP_FIFTH_SPRITE 64
#define TI_VDP_COLLISION 32

// --- ti994a.lib: VDP port primitives ---------------------------------------------------------

// One byte to the data port ($8C00) or from it ($8800), at the VDP's auto-incrementing address.
void ti_vdp_write_data(unsigned char value);
unsigned char ti_vdp_read_data();
// Reads the status register ($8802), which clears its top three bits.
unsigned char ti_vdp_read_status();
// One byte to the address/register port ($8C02): half of a register write or an address set.
void ti_vdp_write_addr(unsigned char value);

// --- ti994a.lib: VDP registers and VRAM ------------------------------------------------------

// Sets VDP register `reg` (0-7). Register 1 is better changed through ti_vdp_set_reg1().
void ti_vdp_write_reg(unsigned char reg, unsigned char value);
// Sets the VDP's address for following writes or reads; it auto-increments after each byte.
void ti_vdp_set_write_address(unsigned int addr);
void ti_vdp_set_read_address(unsigned int addr);
// Copies `count` bytes from `src` to VRAM at `addr`, or reads them from VRAM into `dst`.
void ti_vdp_write(unsigned int addr, unsigned char *src, unsigned int count);
void ti_vdp_read(unsigned int addr, unsigned char *dst, unsigned int count);
// Fills `count` bytes of VRAM at `addr` with `value`.
void ti_vdp_fill(unsigned int addr, unsigned char value, unsigned int count);
// Writes register 1 as `flags` (bits 0-6) with the 16KB bit always set, and remembers it so
// ti_display_on()/ti_display_off() and ti_sprite_size() change only their own bits.
void ti_vdp_set_reg1(unsigned char flags);
unsigned char ti_vdp_reg1();
// Enables or blanks the display (register 1 bit 6).
void ti_display_on();
void ti_display_off();
// Sets the backdrop (border) color, register 7's low nibble, keeping the text-mode foreground.
void ti_set_backdrop(unsigned char color);
// Busy-waits for the next end-of-frame flag in the status register.
void ti_vdp_wait_frame();
// Masks every interrupt (LIMI 0).
void ti_interrupts_off();

// --- ti994a.lib: display modes and text ------------------------------------------------------

// Graphics Mode I, 32x24 tiles: the VRAM layout above, the built-in font in tiles 32-126, every
// tile white on transparent over a black backdrop, display enabled. The name table and sprites
// are left as they were.
void ti_vdp_init_text_mode();
// Text mode, 40x24 characters of 6x8 pixels (the two rightmost pattern columns aren't shown):
// name table at $1800, the built-in font in tiles 32-126, characters in `fg` on `bg`, display
// enabled. Sprites are not displayed in this mode.
void ti_vdp_init_text40_mode(unsigned char fg, unsigned char bg);
// Loads the built-in font into pattern-table tiles 32-126 (ti994a_font.lib).
void ti_vdp_load_font();
// The text width the last ti_vdp_init_*_mode() selected: TI_COLS or TI_TEXT40_COLS.
unsigned char ti_text_cols();
// Fills the name table's 24 rows with spaces.
void ti_cls();
// Writes one character at (row, col), 0-based.
void ti_putc(unsigned char row, unsigned char col, char c);
// Writes a NUL-terminated string from (row, col) rightward, without wrapping.
void ti_puts(unsigned char row, unsigned char col, char *s);

// --- ti994a_video.lib: colors and patterns ----------------------------------------------------

// Graphics Mode I: sets the colors of tiles group*8 to group*8+7 (group 0-31), foreground for set
// pattern bits and background for clear ones (TI_TRANSPARENT shows the backdrop).
void ti_set_tile_colors(unsigned char group, unsigned char fg, unsigned char bg);
// Replaces tile `tile`'s 8 pattern bytes, top row first, bit 7 leftmost.
void ti_set_tile_pattern(unsigned char tile, unsigned char *rows);

// --- ti994a_video.lib: sprites ----------------------------------------------------------------

#define TI_SPRITES 32
// A sprite's Y of 208 ends the sprite list: it and every later sprite are not drawn.
#define TI_SPRITE_END_Y 208
// Added to a sprite's color, shifts it 32 pixels left so it can enter from the left edge.
#define TI_SPRITE_EARLY_CLOCK 128

// Sets sprite `n` (0-31): it is drawn with its top-left pixel at column x and line y + 1, using
// sprite pattern `pattern` (a multiple of 4 for 16x16 sprites) in `color`.
void ti_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern,
                   unsigned char color);
// Moves sprite `n` without changing its pattern or color.
void ti_sprite_move(unsigned char n, unsigned char x, unsigned char y);
// Ends the sprite list at sprite `n`, hiding it and every sprite after it.
void ti_sprite_end(unsigned char n);
// Copies `count` bytes to the sprite generator table from 8-byte pattern `pattern` onward (8
// bytes per 8x8 pattern, 32 per 16x16 one: its four 8x8 quarters in the order top-left,
// bottom-left, top-right, bottom-right).
void ti_sprite_pattern(unsigned char pattern, unsigned char *rows, unsigned int count);
// Selects 16x16 sprites when `large` is nonzero (8x8 otherwise) and doubles every sprite pixel
// when `magnify` is nonzero.
void ti_sprite_size(unsigned char large, unsigned char magnify);

// --- ti994a_bitmap.lib: Graphics Mode II bitmap ------------------------------------------------

#define TI_BITMAP_WIDTH 256
#define TI_BITMAP_HEIGHT 192

// Switches to Graphics Mode II as a 256x192 bitmap: the name table holds tiles 0-255 in each
// third of the screen, every pixel is cleared, every 8-pixel row is colored fg on bg, and the
// display is enabled. Overwrites the font.
void ti_vdp_init_bitmap_mode(unsigned char fg, unsigned char bg);
// Sets the pixel at (x, y), 0-191 down, and gives its 8-pixel row the foreground color `color`
// (the hardware has one foreground and one background color per 8x1 pixel row).
void ti_plot(unsigned char x, unsigned char y, unsigned char color);
// Clears the pixel at (x, y) to the background color.
void ti_unplot(unsigned char x, unsigned char y);
// Nonzero if the pixel at (x, y) is set.
unsigned char ti_point(unsigned char x, unsigned char y);

// --- ti994a_bitmap.lib: Multicolor mode ----------------------------------------------------------

#define TI_MC_WIDTH 64
#define TI_MC_HEIGHT 48

// Switches to Multicolor mode, 64x48 blocks of 4x4 pixels each with its own color: the name table
// holds the layout the mode needs (row r of tiles uses names (r/4)*32 to (r/4)*32+31), every block
// is set to `color`, and the display is enabled. Overwrites the font.
void ti_vdp_init_multicolor_mode(unsigned char color);
// Sets block (x, y), x 0-63 and y 0-47, to `color`.
void ti_mc_plot(unsigned char x, unsigned char y, unsigned char color);
// The color of block (x, y).
unsigned char ti_mc_point(unsigned char x, unsigned char y);

// --- ti994a_cru.lib: CRU bits -------------------------------------------------------------------

// Sets (value nonzero) or clears CRU output bit `bit` (0-4095) with SBO/SBZ.
void ti_cru_write_bit(unsigned int bit, unsigned char value);
// Reads CRU input bit `bit` (0-4095) with TB: 1 or 0.
unsigned char ti_cru_read_bit(unsigned int bit);

// --- ti994a_cru.lib: keyboard ---------------------------------------------------------------

// Selects matrix column `col` (0-7; 6 and 7 are the joysticks) for ti_key_row(), with the TMS9901
// in interrupt mode and the Alpha Lock request (P5) off.
void ti_key_select_column(unsigned char col);
// The selected column's 8 rows (INT3-INT10), raw and active-low: bit n is 0 while the key on row
// n is held. Keys by column, rows 0-7 (MAME ti99_4x.cpp, Ninerpedia):
//   0: =  space  enter  -  fctn  shift  ctrl  -
//   1: .  L  O  9  2  S  W  X
//   2: ,  K  I  8  3  D  E  C
//   3: M  J  U  7  4  F  R  V
//   4: N  H  Y  6  5  G  T  B
//   5: /  ;  P  0  1  A  Q  Z
unsigned char ti_key_row();
// 1 while the key at (col 0-5, row 0-7) is held, 0 otherwise.
unsigned char ti_key_down(unsigned char col, unsigned char row);
// 1 if any key in columns 0-5 is held, modifiers included.
unsigned char ti_any_key_down();

#define TI_MOD_FCTN 1
#define TI_MOD_SHIFT 2
#define TI_MOD_CTRL 4
#define TI_MOD_ALPHA_LOCK 8

// The modifiers held: TI_MOD_FCTN/SHIFT/CTRL, plus TI_MOD_ALPHA_LOCK while Alpha Lock is down.
unsigned char ti_key_modifiers();
// 1 while the Alpha Lock key is locked down. Reads INT7 with P5 low and column 0 selected, so a
// held FCTN key (column 0's INT7 key) also reads as Alpha Lock.
unsigned char ti_alpha_lock();
// The character of the first held non-modifier key, scanning columns 0-5 and rows 0-7, or 0 if
// none is held: letters in lower case, or upper case with SHIFT or Alpha Lock; digits and
// punctuation as printed on the key, with SHIFT their shifted symbol (1-0 give !@#$%^&*(),
// = + . > , < / - ; :); Enter gives 13. FCTN and CTRL don't change the result; read them with
// ti_key_modifiers().
unsigned char ti_key_ascii();

// --- ti994a_cru.lib: joysticks ------------------------------------------------------------------

#define TI_JOY_FIRE 1
#define TI_JOY_LEFT 2
#define TI_JOY_RIGHT 4
#define TI_JOY_DOWN 8
#define TI_JOY_UP 16

// Joystick `player` (0 or 1, matrix column 6 or 7): TI_JOY_* bits, set while held. With Alpha
// Lock down, the console's wiring keeps TI_JOY_UP from reading.
unsigned char ti_joystick(unsigned char player);

// --- ti994a_cru.lib: cassette lines ------------------------------------------------------------

// Turns the motor of cassette `unit` (1 or 2) on (nonzero) or off.
void ti_cassette_motor(unsigned char unit, unsigned char on);
// Opens (nonzero) or closes the audio gate that mixes the tape signal into the console's sound.
void ti_cassette_audio_gate(unsigned char on);
// Sets the tape output level (0 or 1).
void ti_cassette_write(unsigned char level);
// The tape input level, 0 or 1.
unsigned char ti_cassette_read();

// --- ti994a_cru.lib: TMS9901 timer ---------------------------------------------------------------

// The timer counts down at the TMS9901's 3MHz clock / 64 = 46875Hz, reloading from its start
// value when it reaches 0.
#define TI_TIMER_HZ 46875u

// Loads the 14-bit timer with `count` (1-16383) and restarts it; 0 stops it.
void ti_timer_start(unsigned int count);
// The timer's current value.
unsigned int ti_timer_read();

// --- ti994a_sound.lib: sound chip (SN94624/TMS9919, write port $8400) ---------------------

// Channels 0-2 are the tone generators, 3 the noise generator.
#define TI_NOISE_CHANNEL 3
// Attenuation 0 is loudest, each step 2dB quieter, TI_SOUND_OFF silent.
#define TI_SOUND_OFF 15
// Noise shift rates: the 3.58MHz clock divided by 512, 1024 or 2048, or tone channel 2's rate.
#define TI_NOISE_FAST 0
#define TI_NOISE_MEDIUM 1
#define TI_NOISE_SLOW 2
#define TI_NOISE_TONE2 3

// One byte to the sound chip.
void ti_sound_write(unsigned char value);
// Sets tone channel `channel` (0-2) to the 10-bit period `period`; the tone is
// 3579545 / (32 * period) Hz.
void ti_sound_tone(unsigned char channel, unsigned int period);
// The period closest to `hz`, limited to 1-1023 (so `hz` below 110 gives the lowest tone).
unsigned int ti_sound_period(unsigned int hz);
// Sets channel `channel`'s (0-3) attenuation.
void ti_sound_volume(unsigned char channel, unsigned char attenuation);
// Sets the noise generator: white noise when `white` is nonzero, periodic otherwise, at shift
// rate `rate` (TI_NOISE_*).
void ti_sound_noise(unsigned char white, unsigned char rate);
// Silences all four channels.
void ti_sound_off();

#endif
