#ifndef RCC_RT_SNES_H
#define RCC_RT_SNES_H

// Super Nintendo/Super Famicom runtime for rcc's `--target=w65816` (linked with
// `--format=snesrom` - see src/fileformat/snesrom/SnesRomFormat.h). The program runs from LoROM
// cartridge ROM at $8000 and keeps its globals in the console's WRAM, mirrored into bank 0's own
// low page at $0000-$1FFF (see src/codegen/w65816/W65816Codegen.h's "SINGLE BANK ONLY" comment
// and src/linker/factory/W65816LinkerFactory.h).
//
// Every piece of hardware here is memory-mapped (the 65816, like the 6502 it extends, has no
// port I/O), so every register below is accessed through a plain `*(unsigned char *)addr` or
// `*(unsigned int *)addr` dereference - the same idiom src/rt/c64/ and src/rt/vic20/ use for the
// VIC-II/SID/CIA. Register names and bit layouts are from the long-public, widely mirrored SNES
// hardware references (the "SNES Development Wiki"/"Super Famicom Development Wiki" memory-map
// and PPU/DMA pages, and Nintendo's own developer documentation as reproduced there) - reverse-
// engineered, community-documented hardware, the same "best effort, no official manual bundled"
// caveat src/rt/trs80/'s own header comment makes.
//
// VBLANK: this runtime never enables NMI ($4200 bit 7 stays clear) or clears the interrupt-
// disable flag, so it never installs or relies on an interrupt handler - every cartridge vector
// in src/fileformat/snesrom/SnesRomFormat.h points at the program's own entry point, which is
// safe only because of that. Instead, snes_wait_vblank() polls $4212 bit 7 (the same bit an NMI
// handler would otherwise learn about from $4210) - a documented, commonly used alternative to
// NMI-driven timing that needs no second, independently addressed handler at a fixed location
// (see that format header's own comment on why this backend made that choice).
//
// AUDIO IS OUT OF SCOPE: all SNES sound goes through a Sony SPC700 coprocessor with its own
// separate 64KB address space and its own program, driven over the 4-port APU communication
// area ($2140-$2143) - this runtime exposes those four ports directly (snes_apu_read_port()/
// snes_apu_write_port()) so a caller can hand-roll the upload handshake, but provides no SPC700
// driver, no sound engine and no bundled SPC700 program: writing one means assembling SPC700
// code, a wholly different instruction set this project's compiler does not target. See
// docs/known-bugs.md.
//
// MODE 7, WINDOWS AND COLOR MATH are not wrapped: this runtime covers Mode 0-6 background setup,
// VRAM/CGRAM/OAM access (by CPU or DMA), sprites, scrolling, joypad input and vblank timing -
// Mode 7's own rotation/scaling matrix registers ($211B-$2120), the window-mask registers
// ($2123-$212B, $212E-$212F) and the color-math registers ($2130-$2132) are left for a caller to
// poke directly via snes_poke()/snes_peek() if needed.
//
// HDMA (per-scanline automatic DMA, $420C/the same $43xx channel registers in HDMA mode) isn't
// wrapped either - only ordinary one-shot CPU-to-PPU DMA (snes_dma_to_ppu()).

// --- Raw register access, for anything this runtime doesn't wrap directly ----------------------

unsigned char snes_peek(unsigned int addr);
void snes_poke(unsigned int addr, unsigned char value);
unsigned int snes_peek16(unsigned int addr);
void snes_poke16(unsigned int addr, unsigned int value);

// --- Display ------------------------------------------------------------------------------------

// INIDISP ($2100): bit 7 forces a blank screen regardless of brightness; bits 0-3 are brightness
// 0 (off) - 15 (full).
void snes_set_brightness(unsigned char level);
void snes_display_on(void);
void snes_display_off(void);

// BGMODE ($2105): background mode 0-7 in bits 0-2; bit 3 selects BG3's priority in mode 1.
void snes_set_bg_mode(unsigned char mode, unsigned char bg3_priority);
// TM/TS ($212C/$212D): bits 0-3 enable BG1-4, bit 4 enables sprites, on the main/sub screen.
#define SNES_SCREEN_BG1 1
#define SNES_SCREEN_BG2 2
#define SNES_SCREEN_BG3 4
#define SNES_SCREEN_BG4 8
#define SNES_SCREEN_OBJ 16
void snes_set_main_screen(unsigned char mask);
void snes_set_sub_screen(unsigned char mask);

// BG1SC-BG4SC ($2107-$210A): bits 2-7 are the tilemap's VRAM address (in 2KB units); bits 0-1
// its size (0 = 32x32, 1 = 64x32, 2 = 32x64, 3 = 64x64).
void snes_set_bg_tilemap(unsigned char bg, unsigned char vram_addr_2k, unsigned char size);
// BG12NBA/BG34NBA ($210B/$210C): each nibble is a background's character (tile pattern) data
// base address, in 4KB units.
void snes_set_bg_chr_base(unsigned char bg1, unsigned char bg2, unsigned char bg3, unsigned char bg4);
// BG1HOFS/BG1VOFS .. BG4VOFS ($210D-$2114): 10-bit scroll position per background, each written
// as two successive byte writes (low then high 3 bits) per the hardware's own latch.
void snes_set_bg_scroll(unsigned char bg, unsigned int x, unsigned int y);

// SETINI ($2133) bit 3: 0 selects 224-line (NTSC-standard) overscan, 1 selects 239 lines.
void snes_set_overscan(unsigned char tall);
// SETINI bit 0: double-height/double-width background tiles' interlace mode isn't wrapped;
// SETINI bit 5 (external sync) and bit 6 (pseudo-hires) aren't either - direct snes_poke(0x2133,
// ...) if needed.

// --- VRAM / CGRAM / OAM ---------------------------------------------------------------------

// VMAIN ($2115): bit 7 selects address increment after the high or low data byte; bits 0-1 pick
// the increment amount (0=1,1=32,2=128,3=128 word). snes_vram_set_address() uses the common
// "increment by 1 word after the high byte" mode (VMAIN=$80).
void snes_vram_set_address(unsigned int word_addr);
// Writes one word to VMDATAL/VMDATAH ($2118/$2119) at the current address, then advances it.
void snes_vram_write_word(unsigned int value);
unsigned int snes_vram_read_word(void);
// Writes `count` words from `src` (a RAM buffer) starting at `word_addr`, via the CPU (one word
// at a time) - see snes_dma_to_ppu() for the DMA-driven equivalent.
void snes_vram_write_block(unsigned int word_addr, const unsigned int *src, unsigned int count);

// CGADD ($2121) / CGDATA ($2122): CGRAM holds 256 BGR555 colors (16-bit, 5 bits each of blue/
// green/red, bit 15 unused) - entries 0-127 for backgrounds (16 palettes of 8, or 8 of 16 in
// 16-color BG modes), 128-255 for sprites.
void snes_cgram_set_address(unsigned char color_index);
void snes_cgram_write(unsigned int bgr555);
// Packs three 5-bit (0-31) components into BGR555 and writes it at `color_index`.
void snes_set_palette_color(unsigned char color_index, unsigned char r, unsigned char g, unsigned char b);

// OAMADDL/OAMADDH ($2102/$2103): OAM address in words (0-271); bit 15 of OAMADDH is the obsolete
// "priority rotation" bit, left clear here.
void snes_oam_set_address(unsigned int word_addr);
void snes_oam_write_byte(unsigned char value);
// OBSEL ($2101): bits 0-2 pick the small/large sprite size pair; bits 3-4 the sprite tile base
// address (in 8KB units, high nibble doubles as the tile-gap selector - see the hardware
// reference for the exact pairing; this runtime passes the byte through unchanged).
void snes_set_sprite_size(unsigned char obsel);
// Sets OAM entry `n` (0-127): position, tile, and the attribute byte (palette in bits 0-2, bit 4
// priority bits 4-5, bit 6 horizontal flip, bit 7 vertical flip - see OAM's own documented
// layout). The size/second-table bits (big sprite flag, x most-significant bit) are written to
// the OAM second table automatically.
void snes_sprite_set(unsigned char n, unsigned int x, unsigned char y, unsigned char tile, unsigned char attr,
                      unsigned char size_flag);
// Moves sprite n off the visible 256x224 area without touching the first OAM table, by writing
// y=240 (below the display) - there is no separate "end of list" marker the way the SMS/NES PPUs
// have.
void snes_sprite_hide(unsigned char n);

// --- DMA ------------------------------------------------------------------------------------

// MDMAEN ($420B) / DMAPx/BBADx/A1TxL/A1TxH/A1Bx/DASxL/DASxH ($43x0-$43x5, x = channel 0-7):
// copies `count` bytes from `src` (always bank 0 - see W65816Codegen.h's "SINGLE BANK ONLY") to
// PPU register `ppu_reg` ($21xx) using DMA transfer mode `mode` (0 = 1 register repeated, 1 = 2
// registers alternating - e.g. VMDATAL/VMDATAH - 2 = 1 register twice, 3 = 2 registers each
// twice). This is this runtime's one-shot general-purpose DMA helper; snes_vram_dma()/
// snes_cgram_dma() are built on it with the common modes already chosen.
void snes_dma_to_ppu(unsigned char channel, unsigned char mode, unsigned char ppu_reg, const unsigned char *src,
                      unsigned int count);
// `word_addr`/`count` are in words; builds on snes_dma_to_ppu() with VMDATAL (mode 1, so each
// transferred word's low/high byte alternately feed VMDATAL/VMDATAH) after setting the VRAM
// address and VMAIN's word-increment mode.
void snes_vram_dma(unsigned int word_addr, const unsigned int *src, unsigned int count);
// Builds on snes_dma_to_ppu() with CGDATA (mode 0: one byte register, so this transfers 2*count
// raw bytes - CGRAM has no separate low/high data port the way VRAM does).
void snes_cgram_dma(unsigned char color_index, const unsigned int *src, unsigned int count);

// --- Joypad ---------------------------------------------------------------------------------

// NMITIMEN ($4200) bit 0: enables the automatic joypad read that runs during every vblank,
// landing in $4218-$421F 4224 master clock cycles later - always enabled by snes_init(), since
// nothing here uses the alternative manual $4016/$4017 strobe-and-shift-in protocol.
void snes_enable_auto_joypad(void);
// Button bit layout of $4218/$421A (controller 1/2's own 16-bit auto-read word): bit 15 B, 14 Y,
// 13 Select, 12 Start, 11-8 Up/Down/Left/Right, 7 A, 6 X, 5 L, 4 R, 3-0 always 0 (a real
// SNES pad; a multitap/other peripheral reports differently and isn't handled here).
#define SNES_BTN_B 0x8000u
#define SNES_BTN_Y 0x4000u
#define SNES_BTN_SELECT 0x2000u
#define SNES_BTN_START 0x1000u
#define SNES_BTN_UP 0x0800u
#define SNES_BTN_DOWN 0x0400u
#define SNES_BTN_LEFT 0x0200u
#define SNES_BTN_RIGHT 0x0100u
#define SNES_BTN_A 0x0080u
#define SNES_BTN_X 0x0040u
#define SNES_BTN_L 0x0020u
#define SNES_BTN_R 0x0010u
// Controller 0 or 1. Waits out any auto-read still in progress (HVBJOY/$4212 bit 0) first, so a
// caller never reads a half-updated word.
unsigned int snes_joypad_read(unsigned char controller);

// --- Vblank / timing -------------------------------------------------------------------------

// HVBJOY ($4212) bit 7.
unsigned char snes_in_vblank(void);
// Polls $4212 bit 7 for the vblank period to START (so this returns at most once per frame even
// if called again before the next vblank ends) - first waits for bit 7 to be clear (in case
// called while already inside vblank), then for it to become set.
void snes_wait_vblank(void);
// Calls snes_wait_vblank() `frames` times.
void snes_wait_frames(unsigned int frames);

// --- Hardware multiply/divide ($4202-$4206/$4214-$4217) -------------------------------------

// WRMPYA/WRMPYB ($4202/$4203) -> RDMPYL/RDMPYH ($4216/$4217), unsigned 8x8->16. Takes 8 CPU
// cycles; this runtime busy-waits that long via a fixed-count loop rather than a real timer.
unsigned int snes_hw_multiply(unsigned char a, unsigned char b);
// WRDIVL/WRDIVH/WRDIVB ($4204-$4206) -> RDDIVL/RDDIVH (quotient, $4214/$4215)/RDMPYL/RDMPYH
// (remainder, $4216/$4217), unsigned 16/8->16r8. Takes 16 CPU cycles, busy-waited the same way.
// `remainder`, if not null, receives the 8-bit remainder.
unsigned int snes_hw_divide(unsigned int dividend, unsigned char divisor, unsigned char *remainder);

// --- System / ROM access speed ---------------------------------------------------------------

// MEMSEL ($420D) bit 0: FastROM (3.58MHz access, banks $80-$FF) vs SlowROM (2.68MHz, every
// bank) - meaningless here since this backend's own LoROM image is a single, fixed bank-0 ($00)
// mapping (see SnesRomFormat.h); provided only for a caller that maps additional hardware
// expecting it set a particular way. Left at its only meaningful value for bank $00 (SlowROM,
// value 0) by snes_init(); calling this with a nonzero value has no effect on this program's own
// code/data, which is always accessed at bank-$00 (SlowROM) timing regardless.
void snes_set_fast_rom(unsigned char fast);

// APU communication ports ($2140-$2143, mirrored through $217F) - see this header's own comment
// on why there is no bundled SPC700 driver.
unsigned char snes_apu_read_port(unsigned char port);
void snes_apu_write_port(unsigned char port, unsigned char value);

// Forces a blank screen, disables sprites/backgrounds, zeroes CGRAM (so a blanked screen is
// black rather than whatever garbage power-on left in CGRAM), and enables the automatic joypad
// read - the common setup every example/program here runs once before touching any other PPU
// register. Does not clear VRAM (8KB words - too slow to be worth doing unconditionally; call
// snes_vram_write_block()/snes_vram_dma() with zeroes first if a program needs a clean slate).
void snes_init(void);

#endif
