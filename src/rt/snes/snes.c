#include "snes.h"

unsigned char snes_peek(unsigned int addr) {
    return *(unsigned char *)addr;
}

void snes_poke(unsigned int addr, unsigned char value) {
    *(unsigned char *)addr = value;
}

unsigned int snes_peek16(unsigned int addr) {
    return *(unsigned int *)addr;
}

void snes_poke16(unsigned int addr, unsigned int value) {
    *(unsigned int *)addr = value;
}

// --- Display ------------------------------------------------------------------------------------

#define INIDISP 0x2100u
#define BGMODE 0x2105u
#define BG1SC 0x2107u
#define BG12NBA 0x210Bu
#define BG34NBA 0x210Cu
#define BG1HOFS 0x210Du
#define SETINI 0x2133u
#define TM 0x212Cu
#define TS 0x212Du

void snes_set_brightness(unsigned char level) {
    snes_poke(INIDISP, (unsigned char)(level & 0x0F));
}

void snes_display_on(void) {
    snes_poke(INIDISP, (unsigned char)(snes_peek(INIDISP) & 0x0F));
}

void snes_display_off(void) {
    snes_poke(INIDISP, (unsigned char)(snes_peek(INIDISP) | 0x80));
}

void snes_set_bg_mode(unsigned char mode, unsigned char bg3_priority) {
    unsigned char v = (unsigned char)(mode & 0x07);
    if (bg3_priority) v = (unsigned char)(v | 0x08);
    snes_poke(BGMODE, v);
}

void snes_set_main_screen(unsigned char mask) {
    snes_poke(TM, mask);
}

void snes_set_sub_screen(unsigned char mask) {
    snes_poke(TS, mask);
}

void snes_set_bg_tilemap(unsigned char bg, unsigned char vram_addr_2k, unsigned char size) {
    snes_poke((unsigned int)(BG1SC + bg), (unsigned char)((vram_addr_2k << 2) | (size & 0x03)));
}

void snes_set_bg_chr_base(unsigned char bg1, unsigned char bg2, unsigned char bg3, unsigned char bg4) {
    snes_poke(BG12NBA, (unsigned char)((bg2 << 4) | (bg1 & 0x0F)));
    snes_poke(BG34NBA, (unsigned char)((bg4 << 4) | (bg3 & 0x0F)));
}

void snes_set_bg_scroll(unsigned char bg, unsigned int x, unsigned int y) {
    unsigned int reg = BG1HOFS + (unsigned int)bg * 4;
    snes_poke(reg, (unsigned char)(x & 0xFF));
    snes_poke(reg, (unsigned char)((x >> 8) & 0x03));
    snes_poke(reg + 1, (unsigned char)(y & 0xFF));
    snes_poke(reg + 1, (unsigned char)((y >> 8) & 0x03));
}

void snes_set_overscan(unsigned char tall) {
    unsigned char v = snes_peek(SETINI);
    if (tall) {
        snes_poke(SETINI, (unsigned char)(v | 0x08));
    } else {
        snes_poke(SETINI, (unsigned char)(v & ~0x08));
    }
}

// --- VRAM / CGRAM / OAM ---------------------------------------------------------------------

#define VMAIN 0x2115u
#define VMADDL 0x2116u
#define VMDATAL 0x2118u
#define VMDATAH 0x2119u
#define VMDATALREAD 0x2139u
#define VMDATAHREAD 0x213Au
#define CGADD 0x2121u
#define CGDATA 0x2122u
#define OAMADDL 0x2102u
#define OAMDATA 0x2104u
#define OAMDATAREAD 0x2138u
#define OBSEL 0x2101u

void snes_vram_set_address(unsigned int word_addr) {
    snes_poke(VMAIN, 0x80);  // increment by 1 word, after the high byte is written
    snes_poke16(VMADDL, word_addr);
}

void snes_vram_write_word(unsigned int value) {
    snes_poke16(VMDATAL, value);
}

unsigned int snes_vram_read_word(void) {
    return snes_peek16(VMDATALREAD);
}

void snes_vram_write_block(unsigned int word_addr, const unsigned int *src, unsigned int count) {
    unsigned int i;
    snes_vram_set_address(word_addr);
    for (i = 0; i < count; i++) snes_vram_write_word(src[i]);
}

void snes_cgram_set_address(unsigned char color_index) {
    snes_poke(CGADD, color_index);
}

void snes_cgram_write(unsigned int bgr555) {
    snes_poke(CGDATA, (unsigned char)(bgr555 & 0xFF));
    snes_poke(CGDATA, (unsigned char)((bgr555 >> 8) & 0xFF));
}

void snes_set_palette_color(unsigned char color_index, unsigned char r, unsigned char g, unsigned char b) {
    unsigned int bgr555 = ((unsigned int)(b & 0x1F) << 10) | ((unsigned int)(g & 0x1F) << 5) | (r & 0x1F);
    snes_cgram_set_address(color_index);
    snes_cgram_write(bgr555);
}

void snes_oam_set_address(unsigned int word_addr) {
    snes_poke16(OAMADDL, word_addr);
}

void snes_oam_write_byte(unsigned char value) {
    snes_poke(OAMDATA, value);
}

void snes_set_sprite_size(unsigned char obsel) {
    snes_poke(OBSEL, obsel);
}

void snes_sprite_set(unsigned char n, unsigned int x, unsigned char y, unsigned char tile, unsigned char attr,
                      unsigned char size_flag) {
    unsigned char lowx = (unsigned char)(x & 0xFF);
    unsigned char xmsb = (x > 0xFF) ? 1 : 0;
    unsigned char pair;
    unsigned int secondByte;
    unsigned int secondBit;

    snes_oam_set_address((unsigned int)n * 4);
    snes_oam_write_byte(lowx);
    snes_oam_write_byte(y);
    snes_oam_write_byte(tile);
    snes_oam_write_byte(attr);

    // The second OAM table (128 sprites' x-high-bit and size flag, packed 4 per byte) starts at
    // word 256 (byte 512): sprite n's bits sit at bit (n & 3) * 2.
    secondByte = 512 + (unsigned int)(n / 4);
    secondBit = (unsigned int)(n % 4) * 2;
    snes_oam_set_address(secondByte);
    pair = snes_peek(OAMDATAREAD);  // the second table is read/modify/write
    pair = (unsigned char)(pair & ~(0x03u << secondBit));
    if (xmsb) pair = (unsigned char)(pair | (0x01u << secondBit));
    if (size_flag) pair = (unsigned char)(pair | (0x02u << secondBit));
    snes_oam_set_address(secondByte);
    snes_oam_write_byte(pair);
}

void snes_sprite_hide(unsigned char n) {
    snes_oam_set_address((unsigned int)n * 4);
    snes_oam_write_byte(0);
    snes_oam_write_byte(240);
}

// --- DMA ------------------------------------------------------------------------------------

#define MDMAEN 0x420Bu
#define DMAP0 0x4300u
#define BBAD0 0x4301u
#define A1T0L 0x4302u
#define A1B0 0x4304u
#define DAS0L 0x4305u

// `src` is always a plain WRAM address within this backend's one 64KB bank (see
// W65816Codegen.h's "SINGLE BANK ONLY"), so the DMA source bank byte (A1Bx) is always 0 -
// correct for every caller here, never a ROM pointer (DMA can read ROM too, but nothing in this
// runtime does).
void snes_dma_to_ppu(unsigned char channel, unsigned char mode, unsigned char ppu_reg, const unsigned char *src,
                      unsigned int count) {
    unsigned int base = DMAP0 + (unsigned int)channel * 0x10;

    snes_poke(base, mode);
    snes_poke((unsigned int)(base + 1), ppu_reg);
    snes_poke16((unsigned int)(base + 2), (unsigned int)src);
    snes_poke((unsigned int)(base + 4), 0);
    snes_poke16((unsigned int)(base + 5), count);
    snes_poke(MDMAEN, (unsigned char)(1u << channel));
}

void snes_vram_dma(unsigned int word_addr, const unsigned int *src, unsigned int count) {
    snes_vram_set_address(word_addr);
    // `(unsigned char *)expr`, never `(const unsigned char *)expr`: a cast to a const-qualified
    // pointer type isn't part of this project's C subset grammar (only the parameter/variable
    // declaration form is) - rcc's own `const` is a write-rejection annotation IRBuilder checks
    // at the declaration site, not a type cast ever needs to spell out again.
    snes_dma_to_ppu(0, 1, (unsigned char)(VMDATAL & 0xFF), (unsigned char *)src, count * 2);
}

void snes_cgram_dma(unsigned char color_index, const unsigned int *src, unsigned int count) {
    snes_cgram_set_address(color_index);
    snes_dma_to_ppu(0, 0, (unsigned char)(CGDATA & 0xFF), (unsigned char *)src, count * 2);
}

// --- Joypad ---------------------------------------------------------------------------------

#define NMITIMEN 0x4200u
#define HVBJOY 0x4212u
#define JOY1L 0x4218u
#define JOY2L 0x421Au

void snes_enable_auto_joypad(void) {
    snes_poke(NMITIMEN, (unsigned char)(snes_peek(NMITIMEN) | 0x01));
}

unsigned int snes_joypad_read(unsigned char controller) {
    while (snes_peek(HVBJOY) & 0x01) {
        // Auto-read still in progress - wait for it to finish rather than read a half-updated
        // word.
    }
    return snes_peek16((unsigned int)(controller ? JOY2L : JOY1L));
}

// --- Vblank / timing -------------------------------------------------------------------------

unsigned char snes_in_vblank(void) {
    return (unsigned char)((snes_peek(HVBJOY) & 0x80) != 0);
}

void snes_wait_vblank(void) {
    while (snes_in_vblank()) {
        // Already inside vblank from a previous call - wait for it to end first, so this
        // always returns at most once per frame.
    }
    while (!snes_in_vblank()) {
        // Wait for vblank to start.
    }
}

void snes_wait_frames(unsigned int frames) {
    unsigned int i;
    for (i = 0; i < frames; i++) snes_wait_vblank();
}

// --- Hardware multiply/divide ------------------------------------------------------------------

#define WRMPYA 0x4202u
#define WRMPYB 0x4203u
#define RDMPYL 0x4216u
#define WRDIVL 0x4204u
#define WRDIVH 0x4205u
#define WRDIVB 0x4206u
#define RDDIVL 0x4214u

static void snes_hw_busy_wait(unsigned int cycles) {
    unsigned int i;
    for (i = 0; i < cycles; i++) {
        // One hardware multiply/divide takes a fixed number of CPU cycles (8 or 16); this
        // backend keeps no real cycle-accurate timer, so it busy-waits an equivalent number of
        // loop iterations instead - more than enough margin either way.
    }
}

unsigned int snes_hw_multiply(unsigned char a, unsigned char b) {
    snes_poke(WRMPYA, a);
    snes_poke(WRMPYB, b);
    snes_hw_busy_wait(8);
    return snes_peek16(RDMPYL);
}

unsigned int snes_hw_divide(unsigned int dividend, unsigned char divisor, unsigned char *remainder) {
    snes_poke16(WRDIVL, dividend);
    snes_poke(WRDIVB, divisor);
    snes_hw_busy_wait(16);
    if (remainder) *remainder = (unsigned char)(snes_peek16(RDMPYL) & 0xFF);
    return snes_peek16(RDDIVL);
}

// --- System / APU ---------------------------------------------------------------------------

#define MEMSEL 0x420Du
#define APUIO0 0x2140u

void snes_set_fast_rom(unsigned char fast) {
    snes_poke(MEMSEL, (unsigned char)(fast ? 1 : 0));
}

unsigned char snes_apu_read_port(unsigned char port) {
    return snes_peek((unsigned int)(APUIO0 + (port & 0x03)));
}

void snes_apu_write_port(unsigned char port, unsigned char value) {
    snes_poke((unsigned int)(APUIO0 + (port & 0x03)), value);
}

void snes_init(void) {
    unsigned char i;

    snes_display_off();
    snes_set_main_screen(0);
    snes_set_sub_screen(0);
    for (i = 0; i < 128; i++) {
        snes_cgram_set_address(i);
        snes_cgram_write(0);
        snes_cgram_set_address((unsigned char)(i + 128));
        snes_cgram_write(0);
    }
    snes_set_fast_rom(0);
    snes_enable_auto_joypad();
}
