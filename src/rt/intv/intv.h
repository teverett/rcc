#ifndef RCC_RT_INTV_H
#define RCC_RT_INTV_H

// Mattel Intellivision runtime for rcc's CP1610 backend (--target=cp1610-intv).
//
// Every function pokes or reads hardware directly through its fixed, memory-mapped word address:
// the STIC (AY-3-8900 video chip) registers at $0000-$0032, BACKTAB in System RAM at
// $0200-$02EF, Graphics RAM at $3800-$39FF, and the AY-3-8914 PSG at $01F0-$01FF. Nothing here
// calls the EXEC ROM.
//
// Sources. Addresses and bit layouts are taken from two independent text references that agree
// on every field used here:
//   - Joe Zbiciak's SDK-1600 hardware definitions, examples/library/gimini.asm
//     (sdk-1600.spatula-city.org), which tabulates the STIC, BACKTAB, MOB and PSG registers;
//   - MAME's STIC and Intellivision drivers (src/mame/mattel/stic.cpp, src/mame/mattel/intv.cpp)
//     and its AY-3-8914 register remapping (src/devices/sound/ay8910.cpp).
// The Intellivision wiki (wiki.intellivision.us: STIC, BACKTAB, Graphics ROM, Graphics RAM,
// Picture Encoding, PSG, Memory Map, Hand Controller, VBlank Period 1 and 2) confirms the
// addresses, the color-stack and colored-squares selection bits, the GROM card order and the
// controller ports.
//
// Access windows. The STIC accepts register writes, and GRAM accepts reads and writes, only
// while the display is off or, once it is on, during the VBlank periods that follow each
// VBlank interrupt (wiki: VBlank Period 1/2). Set registers and GRAM before calling
// intv_enable_display(), or from code that runs in VBlank. BACKTAB and the PSG are ordinary
// memory and can be written at any time.

// The STIC's 16-color palette (gimini.asm's color set).
#define INTV_BLACK 0
#define INTV_BLUE 1
#define INTV_RED 2
#define INTV_TAN 3
#define INTV_DARK_GREEN 4
#define INTV_GREEN 5
#define INTV_YELLOW 6
#define INTV_WHITE 7
#define INTV_GREY 8
#define INTV_CYAN 9
#define INTV_ORANGE 10
#define INTV_BROWN 11
#define INTV_PINK 12
#define INTV_LIGHT_BLUE 13
#define INTV_YELLOW_GREEN 14
#define INTV_PURPLE 15

// ---- STIC display control ------------------------------------------------------------------

// Color-stack register `index` (0-3, $0028-$002B) = `color` (0-15).
void intv_set_color_stack(unsigned int index, unsigned int color);

// Border color ($002C) = `color` (0-15).
void intv_set_border_color(unsigned int color);

// Writes the display-enable register ($0020). The STIC shows the next frame only if this is
// written during VBlank Period 1; the value written doesn't matter.
void intv_enable_display();

// Accessing $0021 selects the display mode for following frames: a read selects Color Stack
// mode (which also allows Colored Squares cards), a write selects Foreground/Background mode.
void intv_set_color_stack_mode();
void intv_set_fgbg_mode();

// Horizontal ($0030) and vertical ($0031) display delay, 0-7 pixels each; shifts BACKTAB and
// the MOBs together.
void intv_set_scroll(unsigned int dx, unsigned int dy);

// Edge masking ($0032): nonzero `left` blanks the leftmost card column, nonzero `top` the top
// card row (both drawn in the border color).
void intv_set_edge_mask(unsigned int left, unsigned int top);

// ---- BACKTAB --------------------------------------------------------------------------------

// The 20-column by 12-row background card table at $0200-$02EF, row-major
// (address = $0200 + row*20 + col).
#define INTV_BACKTAB_COLS 20
#define INTV_BACKTAB_ROWS 12

// Writes a BACKTAB word at (row, col), both 0-based; no bounds checking.
void intv_backtab_poke(unsigned int row, unsigned int col, unsigned int value);

// Fills every BACKTAB cell with `value`.
void intv_backtab_fill(unsigned int value);

// The GROM card for ASCII character `c` (32 " " through 126 "~" are GROM cards 0-94).
#define INTV_GROM_CARD(c) ((c) - 32u)

// BACKTAB word layout in Color Stack mode:
//   bits 0-2  foreground color bits 0-2      bits 3-10  card number
//   bit 11    1 = card from GRAM             bit 12     foreground color bit 3
//   bit 13    advance the color stack before this card
// A word with bit 12 set and bit 11 clear is a Colored Squares card instead (see
// intv_colored_squares_word()), so a GROM card's foreground is limited to colors 0-7.
#define INTV_CS_ADVANCE 0x2000u

// A Color Stack mode word for GROM card `card` (0-255) in foreground color `fg` (0-7).
unsigned int intv_cs_grom_word(unsigned int card, unsigned int fg);

// A Color Stack mode word for GRAM card `card` (0-63) in foreground color `fg` (0-15).
unsigned int intv_cs_gram_word(unsigned int card, unsigned int fg);

// A Colored Squares card (Color Stack mode only): four 4x4-pixel squares, top-left `a`,
// top-right `b`, bottom-left `c`, bottom-right `d`, each color 0-6, or 7 for the current
// color-stack color. Colored Squares cards never advance the color stack.
unsigned int intv_colored_squares_word(unsigned int a, unsigned int b, unsigned int c, unsigned int d);

// A Foreground/Background mode word: card `card` (0-63) from GRAM when `gram` is nonzero,
// otherwise from GROM, foreground color `fg` (0-7), background color `bg` (0-15). Layout:
// bits 0-2 fg, bits 3-8 card, bits 9-10 bg bits 0-1, bit 11 GRAM, bit 12 bg bit 3,
// bit 13 bg bit 2.
unsigned int intv_fgbg_word(unsigned int card, unsigned int gram, unsigned int fg, unsigned int bg);

// Writes NUL-terminated ASCII string `s` (characters 32-126) to BACKTAB starting at (row, col)
// as Color Stack mode GROM cards in foreground color `fg` (0-7), continuing onto the next row
// past column 19. Returns the BACKTAB index just past the last card written.
unsigned int intv_print(unsigned int row, unsigned int col, const char *s, unsigned int fg);

// ---- Moving objects (MOBs, sprites 0-7) -----------------------------------------------------

// X register ($0000 + mob): bits 0-7 X position (0 hides the MOB) plus these flags.
#define INTV_MOBX_INTR 0x0100u   // takes part in collision detection
#define INTV_MOBX_VISB 0x0200u   // visible
#define INTV_MOBX_XSIZE 0x0400u  // double width

// Y register ($0008 + mob): bits 0-6 Y position plus these flags.
#define INTV_MOBY_YRES 0x0080u   // 16 rows (two consecutive cards) instead of 8
#define INTV_MOBY_YSIZE2 0x0100u // double height
#define INTV_MOBY_YSIZE4 0x0200u // quadruple height
#define INTV_MOBY_YSIZE8 0x0300u // eight times height
#define INTV_MOBY_XFLIP 0x0400u
#define INTV_MOBY_YFLIP 0x0800u

// Attribute register ($0010 + mob): build with intv_mob_attr(), optionally OR in this flag.
#define INTV_MOBA_PRIO 0x2000u   // drawn behind set background pixels

// Collision register ($0018 + mob): bit n = touched MOB n, plus these bits.
#define INTV_MOB_COLL_BKGD 0x0100u
#define INTV_MOB_COLL_BORDER 0x0200u

// Writes MOB `mob`'s (0-7) X, Y and attribute registers.
void intv_mob_set(unsigned int mob, unsigned int xreg, unsigned int yreg, unsigned int areg);

// An attribute word for card `card` (GROM 0-255, or GRAM 0-63 when `gram` is nonzero) in
// color `color` (0-15): bits 0-2 color bits 0-2, bits 3-10 card, bit 11 GRAM, bit 12 color bit 3.
unsigned int intv_mob_attr(unsigned int card, unsigned int gram, unsigned int color);

// MOB `mob`'s latched collision bits ($0018 + mob), and clearing them by writing 0.
unsigned int intv_mob_collision(unsigned int mob);
void intv_mob_clear_collision(unsigned int mob);

// ---- Graphics RAM ---------------------------------------------------------------------------

// Defines GRAM card `card` (0-63) from 8 row bytes, top row first, bit 7 the leftmost pixel
// (wiki: Picture Encoding); card n occupies $3800 + n*8.
void intv_gram_define(unsigned int card, const unsigned char *rows);

// ---- Sound (AY-3-8914 PSG at $01F0-$01FF) ---------------------------------------------------

// The Intellivision's PSG register numbers (these differ from an AY-3-8910's).
#define INTV_PSG_TONE_A_LO 0
#define INTV_PSG_ENVELOPE_LO 3
#define INTV_PSG_TONE_A_HI 4
#define INTV_PSG_ENVELOPE_HI 7
#define INTV_PSG_MIXER 8
#define INTV_PSG_NOISE 9
#define INTV_PSG_ENVELOPE_SHAPE 10
#define INTV_PSG_VOLUME_A 11
#define INTV_PSG_PORT_RIGHT 14
#define INTV_PSG_PORT_LEFT 15

// Mixer (R8) bits; a set bit turns that source off for that channel.
#define INTV_PSG_TONE_A_OFF 0x01u
#define INTV_PSG_TONE_B_OFF 0x02u
#define INTV_PSG_TONE_C_OFF 0x04u
#define INTV_PSG_NOISE_A_OFF 0x08u
#define INTV_PSG_NOISE_B_OFF 0x10u
#define INTV_PSG_NOISE_C_OFF 0x20u

// Envelope shape (R10) bits.
#define INTV_PSG_ENV_HOLD 0x01u
#define INTV_PSG_ENV_ALTERNATE 0x02u
#define INTV_PSG_ENV_ATTACK 0x04u
#define INTV_PSG_ENV_CONTINUE 0x08u

// A channel volume that follows the envelope generator instead of a fixed level.
#define INTV_PSG_VOLUME_ENVELOPE 0x3Fu

// Raw access to PSG register `reg` (0-15); registers are 8 bits wide.
void intv_psg_write(unsigned int reg, unsigned int value);
unsigned int intv_psg_read(unsigned int reg);

// Channel `channel` (0 = A, 1 = B, 2 = C) tone period, 12 bits (frequency on NTSC is
// 3579545 / (32 * period) Hz; 0 means 4096).
void intv_psg_tone(unsigned int channel, unsigned int period);

// Channel `channel`'s volume: 0-15, or INTV_PSG_VOLUME_ENVELOPE.
void intv_psg_volume(unsigned int channel, unsigned int volume);

// Sets the mixer (R8) to `flags` (INTV_PSG_*_OFF bits). Bits 6-7, the I/O port directions,
// are always written as 0 (input) so the hand controllers stay readable.
void intv_psg_mixer(unsigned int flags);

// Noise period (R9), 5 bits.
void intv_psg_noise(unsigned int period);

// Envelope period (R3 low byte, R7 high byte, 16 bits) and shape (R10, INTV_PSG_ENV_* bits).
// Writing the shape restarts the envelope.
void intv_psg_envelope(unsigned int period, unsigned int shape);

// Sets all three channel volumes to 0 and turns every tone and noise source off.
void intv_psg_silence();

// ---- Hand controllers -----------------------------------------------------------------------

// The master component's controllers are read through PSG I/O ports R14 ($01FE, right
// controller) and R15 ($01FF, left controller). A port reads all ones when nothing is pressed
// and clears bits for each pressed input; intv_read_controller() returns the inverted low 8
// bits, so 0 means no input and each pressed key, disc direction or side button sets its own
// bit pattern (for example keypad "1" gives $81).
#define INTV_CONTROLLER_RIGHT 0
#define INTV_CONTROLLER_LEFT 1
unsigned int intv_read_controller(unsigned int which);

#endif
