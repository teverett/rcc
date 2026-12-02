#include "c64.h"

#define VIC 0xD000u
#define VIC_XMSB 16
#define VIC_CR1 17
#define VIC_RASTER 18
#define VIC_LPX 19
#define VIC_LPY 20
#define VIC_SPRITE_ENABLE 21
#define VIC_CR2 22
#define VIC_YEXPAND 23
#define VIC_MEMORY 24
#define VIC_PRIORITY 27
#define VIC_MULTICOLOR 28
#define VIC_XEXPAND 29
#define VIC_SS_COLLIDE 30
#define VIC_SB_COLLIDE 31
#define VIC_BORDER 32
#define VIC_BACKGROUND 33
#define VIC_SPRITE_MC1 37
#define VIC_SPRITE_MC2 38
#define VIC_SPRITE_COLOR 39
#define CR1_RASTER8 0x80
#define CR1_ECM 0x40
#define CR1_BMM 0x20
#define CR1_DEN 0x10
#define CR2_MCM 0x10
#define HIBASE *(unsigned char *)0x0288u
#define COLOR_RAM 0xD800u
#define CIA2_PRA *(unsigned char *)0xDD00u
#define CIA2_DDRA *(unsigned char *)0xDD02u
// Sprite pointers are the last eight bytes of the 1K of screen memory.
#define SPRITE_POINTERS 0x03F8u

unsigned char c64_vic_read(unsigned char reg) {
    return *(unsigned char *)(VIC + reg);
}

void c64_vic_write(unsigned char reg, unsigned char value) {
    *(unsigned char *)(VIC + reg) = value;
}

// Sets or clears the bits in `mask` of VIC-II register `reg`.
static void vic_bits(unsigned char reg, unsigned char mask, unsigned char on) {
    if (on) {
        c64_vic_write(reg, c64_vic_read(reg) | mask);
    } else {
        c64_vic_write(reg, c64_vic_read(reg) & (255 - mask));
    }
}

void c64_border(unsigned char color) {
    c64_vic_write(VIC_BORDER, color);
}

void c64_background(unsigned char color) {
    c64_vic_write(VIC_BACKGROUND, color);
}

void c64_background_n(unsigned char n, unsigned char color) {
    c64_vic_write(VIC_BACKGROUND + (n & 3), color);
}

// Color registers are four bits wide; the upper four read back as ones.
unsigned char c64_border_color() {
    return c64_vic_read(VIC_BORDER) & 15;
}

unsigned char c64_background_color() {
    return c64_vic_read(VIC_BACKGROUND) & 15;
}

static unsigned int cell_offset(unsigned char col, unsigned char row) {
    return row * 40 + col;
}

void c64_poke_char(unsigned char col, unsigned char row, unsigned char code, unsigned char color) {
    unsigned int off;
    off = cell_offset(col, row);
    *(unsigned char *)((HIBASE << 8) + off) = code;
    *(unsigned char *)(COLOR_RAM + off) = color;
}

unsigned char c64_peek_char(unsigned char col, unsigned char row) {
    return *(unsigned char *)((HIBASE << 8) + cell_offset(col, row));
}

// Color RAM is four bits wide.
unsigned char c64_peek_color(unsigned char col, unsigned char row) {
    return *(unsigned char *)(COLOR_RAM + cell_offset(col, row)) & 15;
}

unsigned int c64_raster() {
    unsigned int line;
    line = c64_vic_read(VIC_RASTER);
    if (c64_vic_read(VIC_CR1) & CR1_RASTER8) line = line + 256;
    return line;
}

void c64_wait_raster(unsigned int line) {
    while (c64_raster() != line) {
    }
}

void c64_sprite_pos(unsigned char n, unsigned int x, unsigned char y) {
    c64_vic_write(n * 2, x & 255);
    c64_vic_write(n * 2 + 1, y);
    vic_bits(VIC_XMSB, 1 << n, x > 255);
}

void c64_sprite_enable(unsigned char n, unsigned char on) {
    vic_bits(VIC_SPRITE_ENABLE, 1 << n, on);
}

void c64_sprite_color(unsigned char n, unsigned char color) {
    c64_vic_write(VIC_SPRITE_COLOR + n, color);
}

void c64_sprite_pointer(unsigned char n, unsigned char block) {
    *(unsigned char *)((HIBASE << 8) + SPRITE_POINTERS + n) = block;
}

void c64_sprite_expand(unsigned char n, unsigned char wide, unsigned char tall) {
    vic_bits(VIC_XEXPAND, 1 << n, wide);
    vic_bits(VIC_YEXPAND, 1 << n, tall);
}

void c64_sprite_multicolor(unsigned char n, unsigned char on) {
    vic_bits(VIC_MULTICOLOR, 1 << n, on);
}

void c64_sprite_multicolors(unsigned char color1, unsigned char color2) {
    c64_vic_write(VIC_SPRITE_MC1, color1);
    c64_vic_write(VIC_SPRITE_MC2, color2);
}

void c64_sprite_behind(unsigned char n, unsigned char behind) {
    vic_bits(VIC_PRIORITY, 1 << n, behind);
}

unsigned char c64_sprite_collisions() {
    return c64_vic_read(VIC_SS_COLLIDE);
}

unsigned char c64_sprite_bg_collisions() {
    return c64_vic_read(VIC_SB_COLLIDE);
}

// CIA 2 port A bits 0-1 select the bank, inverted (%11 is bank 0); they must be outputs.
void c64_vic_bank(unsigned char bank) {
    CIA2_DDRA = CIA2_DDRA | 3;
    CIA2_PRA = (CIA2_PRA & 0xFC) | (3 - (bank & 3));
}

// $D018 bits 4-7 are the screen's 1K block, bits 1-3 the character set's 2K block.
void c64_vic_memory(unsigned char screen, unsigned char charset) {
    c64_vic_write(VIC_MEMORY, ((screen & 15) << 4) | ((charset & 7) << 1));
}

void c64_set_hibase(unsigned char page) {
    HIBASE = page;
}

void c64_bitmap_mode(unsigned char on) {
    vic_bits(VIC_CR1, CR1_BMM, on);
}

void c64_multicolor_mode(unsigned char on) {
    vic_bits(VIC_CR2, CR2_MCM, on);
}

void c64_extended_color_mode(unsigned char on) {
    vic_bits(VIC_CR1, CR1_ECM, on);
}

void c64_screen_on(unsigned char on) {
    vic_bits(VIC_CR1, CR1_DEN, on);
}

// $D013 holds the light pen's X position divided by two.
unsigned int c64_lightpen_x() {
    return c64_vic_read(VIC_LPX) * 2;
}

unsigned char c64_lightpen_y() {
    return c64_vic_read(VIC_LPY);
}
