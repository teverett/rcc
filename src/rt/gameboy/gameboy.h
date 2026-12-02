#ifndef RCC_RT_GAMEBOY_H
#define RCC_RT_GAMEBOY_H

// Game Boy runtime for rcc's `--target=sm83-gameboy` (linked with `--format=gbrom` - see
// src/fileformat/gameboyrom/GameboyRomFormat.h). The program runs from the 32KB cartridge ROM at
// $0000 and keeps its globals in Work RAM at $C000 (see src/codegen/sm83/SM83GameboyEntry.h).
//
// Every piece of hardware here is memory-mapped (Pan Docs, "Memory Map" and "Hardware
// Registers") - unlike a port-mapped Z80 machine, a register read/write is a plain C pointer
// dereference, so none of this needs an `asm { }` block. gameboy_peek()/gameboy_poke() are the
// one primitive everything else is built from.
//
// Text output: the Game Boy has no BIOS and no built-in font (Pan Docs is explicit that the
// console itself draws nothing but the logo before handing off to the cartridge), so there is no
// ready-made character set this runtime could draw into the background tile map without
// inventing one. gameboy_set_tile()/gameboy_load_tile_pattern() are the tile-map/tile-data
// primitives a program builds its own text (or any other graphics) from; the one character
// output this runtime provides outright is gameboy_putc()/gameboy_puts() over the serial (link
// cable) port, the simplest hardware this console has that can carry a byte off the system with
// no font or tile set of its own required - see Pan Docs, "Serial Data Transfer (Link Cable)".
//
// Not implemented: cartridge memory bank controllers (this target's ROM/format support only a
// fixed 32KB "ROM ONLY" cartridge - see docs/known-bugs.md), the Game Boy Color's extra
// registers, and real-time sound sequencing (gameboy_sound_poke() exposes the raw registers;
// building a player/sequencer on top is a program's own job, like every other target's runtime
// here).

// --- Low-level register access -----------------------------------------------------------

unsigned char gameboy_peek(unsigned int addr);
void gameboy_poke(unsigned int addr, unsigned char value);

// --- Interrupts ----------------------------------------------------------------------------

// Hardware interrupt vector bits, for gameboy_set_interrupts_enabled()'s `mask` ($FFFF, IE) and
// gameboy_interrupt_flags()/gameboy_clear_interrupt_flags()' own mask ($FF0F, IF).
#define GAMEBOY_INT_VBLANK 0x01
#define GAMEBOY_INT_LCD_STAT 0x02
#define GAMEBOY_INT_TIMER 0x04
#define GAMEBOY_INT_SERIAL 0x08
#define GAMEBOY_INT_JOYPAD 0x10

// `_ion()`/`_iof()` (this project's own enable/disable-interrupts intrinsics) are the master
// switch; these two control which of the five sources IE lets through once interrupts are on.
void gameboy_set_interrupts_enabled(unsigned char mask);
unsigned char gameboy_interrupt_flags();
void gameboy_clear_interrupt_flags(unsigned char mask);

// --- LCD / display control ($FF40-$FF4B) --------------------------------------------------

#define GAMEBOY_LCDC_BG_ENABLE 0x01
#define GAMEBOY_LCDC_OBJ_ENABLE 0x02
#define GAMEBOY_LCDC_OBJ_SIZE_8X16 0x04
#define GAMEBOY_LCDC_BG_MAP_9C00 0x08
#define GAMEBOY_LCDC_BG_WINDOW_TILES_8000 0x10
#define GAMEBOY_LCDC_WINDOW_ENABLE 0x20
#define GAMEBOY_LCDC_WINDOW_MAP_9C00 0x40
#define GAMEBOY_LCDC_ON 0x80

#define GAMEBOY_STAT_MODE_MASK 0x03
#define GAMEBOY_STAT_LYC_EQUAL 0x04

// Turns the LCD on/off, OR-ing `flags` (the GAMEBOY_LCDC_* bits above, minus GAMEBOY_LCDC_ON
// itself) into LCDC. The LCD must be off before VRAM/OAM can be freely rewritten outside VBlank
// (Pan Docs, "LCDC"), so gameboy_lcd_off() is the usual way to set up tiles/tile maps before
// turning the display on.
void gameboy_lcd_on(unsigned char flags);
void gameboy_lcd_off();
unsigned char gameboy_lcdc();

unsigned char gameboy_stat();
unsigned char gameboy_ly();
void gameboy_set_lyc(unsigned char line);

void gameboy_set_scroll(unsigned char scx, unsigned char scy);
void gameboy_set_window_pos(unsigned char wx, unsigned char wy);

// BGP/OBP0/OBP1 ($FF47-$FF49): four 2-bit shades packed low-to-high, shade 0 lightest.
void gameboy_set_bg_palette(unsigned char palette);
void gameboy_set_obj_palette(unsigned char which, unsigned char palette);

// Blocks until the next VBlank starts (LY reaches 144) - the usual way to pace a frame and the
// only safe time to rewrite OAM/VRAM while the LCD stays on.
void gameboy_wait_vblank();

// Writes one tile index into the $9800 (or, with GAMEBOY_LCDC_BG_MAP_9C00, $9C00) background
// map at column `x` (0-31), row `y` (0-31).
void gameboy_set_tile(unsigned char x, unsigned char y, unsigned char tile);
unsigned char gameboy_get_tile(unsigned char x, unsigned char y);

// Loads one 16-byte (8x8, 2bpp) tile pattern into tile data block 0 ($8000) at `index` (0-255).
// `data` must point at 16 bytes, two per pixel row, low/high bitplane interleaved (Pan Docs,
// "VRAM Tile Data").
void gameboy_load_tile_pattern(unsigned char index, const unsigned char *data);

// --- Serial (link cable) character output ($FF01-$FF02) ------------------------------------

// Sends one byte over the link cable using the Game Boy's own internal clock (so this works
// stand-alone, with nothing attached, the same way a UART TX does - the byte is simply not
// received by anything). Blocks until the (fixed, internal-clock) transfer finishes.
void gameboy_putc(char c);
void gameboy_puts(char *s);

// --- Joypad ($FF00) --------------------------------------------------------------------------

#define GAMEBOY_KEY_RIGHT 0x01
#define GAMEBOY_KEY_LEFT 0x02
#define GAMEBOY_KEY_UP 0x04
#define GAMEBOY_KEY_DOWN 0x08
#define GAMEBOY_KEY_A 0x10
#define GAMEBOY_KEY_B 0x20
#define GAMEBOY_KEY_SELECT 0x40
#define GAMEBOY_KEY_START 0x80

// Every currently-held button, as a bitmask of the GAMEBOY_KEY_* bits above (1 = held) - the
// hardware's own active-low button/direction select and readback already inverted.
unsigned char gameboy_joypad();

// --- Timer ($FF04-$FF07) ---------------------------------------------------------------------

#define GAMEBOY_TAC_ENABLE 0x04
// TAC's clock-select bits: how many CPU cycles make up one TIMA increment.
#define GAMEBOY_TAC_CLOCK_1024 0x00
#define GAMEBOY_TAC_CLOCK_16 0x01
#define GAMEBOY_TAC_CLOCK_64 0x02
#define GAMEBOY_TAC_CLOCK_256 0x03

unsigned char gameboy_div();
unsigned char gameboy_timer_value();
// Starts TIMA counting up from `reload` (also TMA's new value, so TIMA reloads to it on
// overflow) at the given clock-select; `clockSelect | GAMEBOY_TAC_ENABLE` is written to TAC.
void gameboy_timer_start(unsigned char clockSelect, unsigned char reload);
void gameboy_timer_stop();

// --- Sound ($FF10-$FF26) ----------------------------------------------------------------------

#define GAMEBOY_NR10 0xFF10
#define GAMEBOY_NR11 0xFF11
#define GAMEBOY_NR12 0xFF12
#define GAMEBOY_NR13 0xFF13
#define GAMEBOY_NR14 0xFF14
#define GAMEBOY_NR21 0xFF16
#define GAMEBOY_NR22 0xFF17
#define GAMEBOY_NR23 0xFF18
#define GAMEBOY_NR24 0xFF19
#define GAMEBOY_NR30 0xFF1A
#define GAMEBOY_NR31 0xFF1B
#define GAMEBOY_NR32 0xFF1C
#define GAMEBOY_NR33 0xFF1D
#define GAMEBOY_NR34 0xFF1E
#define GAMEBOY_NR41 0xFF20
#define GAMEBOY_NR42 0xFF21
#define GAMEBOY_NR43 0xFF22
#define GAMEBOY_NR44 0xFF23
#define GAMEBOY_NR50 0xFF24
#define GAMEBOY_NR51 0xFF25
#define GAMEBOY_NR52 0xFF26
// Wave RAM for channel 3's custom waveform: 16 bytes, two 4-bit samples each ($FF30-$FF3F).
#define GAMEBOY_WAVE_RAM 0xFF30

// Writes one sound register directly - see the GAMEBOY_NR* addresses above and Pan Docs, "Sound
// Controller" for each register's bit layout. `gameboy_sound_poke(GAMEBOY_NR52, 0x80)` turns the
// whole sound circuit on, which must happen before any other sound register has an effect.
void gameboy_sound_poke(unsigned int reg, unsigned char value);
unsigned char gameboy_sound_peek(unsigned int reg);

#endif
