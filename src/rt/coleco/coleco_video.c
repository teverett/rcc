#include "coleco.h"

void coleco_set_tile_colors(unsigned char group, unsigned char fg, unsigned char bg) {
    coleco_vdp_set_write_address(COLECO_COLOR_TABLE + (group & 31));
    coleco_vdp_write_byte(((fg & 15) << 4) | (bg & 15));
}

void coleco_set_tile_pattern(unsigned char tile, unsigned char *rows) {
    unsigned int addr;
    addr = tile;
    coleco_vdp_write(COLECO_PATTERN_TABLE + (addr << 3), rows, 8);
}

void coleco_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern,
                       unsigned char color) {
    unsigned int addr;
    addr = n & 31;
    coleco_vdp_set_write_address(COLECO_SPRITE_ATTR_TABLE + (addr << 2));
    coleco_vdp_write_byte(y);
    coleco_vdp_write_byte(x);
    coleco_vdp_write_byte(pattern);
    coleco_vdp_write_byte(color & 143);
}

void coleco_sprite_move(unsigned char n, unsigned char x, unsigned char y) {
    unsigned int addr;
    addr = n & 31;
    coleco_vdp_set_write_address(COLECO_SPRITE_ATTR_TABLE + (addr << 2));
    coleco_vdp_write_byte(y);
    coleco_vdp_write_byte(x);
}

void coleco_sprite_end(unsigned char n) {
    unsigned int addr;
    addr = n & 31;
    coleco_vdp_set_write_address(COLECO_SPRITE_ATTR_TABLE + (addr << 2));
    coleco_vdp_write_byte(COLECO_SPRITE_END_Y);
}

void coleco_sprite_pattern(unsigned char pattern, unsigned char *rows, unsigned int count) {
    unsigned int addr;
    addr = pattern;
    coleco_vdp_write(COLECO_SPRITE_PATTERN_TABLE + (addr << 3), rows, count);
}

void coleco_sprite_size(unsigned char large, unsigned char magnify) {
    unsigned char flags;
    flags = coleco_vdp_reg1() & 124;
    if (large) flags = flags | 2;
    if (magnify) flags = flags | 1;
    coleco_vdp_set_reg1(flags);
}

void coleco_vdp_init_bitmap_mode(unsigned char fg, unsigned char bg) {
    unsigned int i;
    coleco_vdp_set_reg1(0);
    coleco_vdp_write_reg(0, 2);    // Graphics Mode II
    coleco_vdp_write_reg(2, 6);    // name table at $1800
    coleco_vdp_write_reg(3, 255);  // color table at $2000, all three thirds
    coleco_vdp_write_reg(4, 3);    // pattern table at $0000, all three thirds
    coleco_vdp_write_reg(5, 54);   // sprite attribute table at $1B00
    coleco_vdp_write_reg(6, 7);    // sprite pattern table at $3800
    coleco_vdp_write_reg(7, bg & 15);
    coleco_vdp_set_write_address(COLECO_NAME_TABLE_BASE);
    i = 0;
    while (i < COLECO_COLS * COLECO_ROWS) {
        coleco_vdp_write_byte(i & 255);
        i = i + 1;
    }
    coleco_vdp_fill(COLECO_PATTERN_TABLE, 0, 6144);
    coleco_vdp_fill(COLECO_COLOR_TABLE, ((fg & 15) << 4) | (bg & 15), 6144);
    coleco_display_on();
}

// Offset of the pattern (and color) byte holding pixel (x, y) within its 6KB table: each
// 8-pixel-high row of tiles takes 256 bytes, each tile 8 bytes, one per pixel row.
static unsigned int bitmap_offset(unsigned char x, unsigned char y) {
    unsigned int row;
    row = y & 248;
    return (row << 5) + (x & 248) + (y & 7);
}

static unsigned char bitmap_mask(unsigned char x) { return 128 >> (x & 7); }

void coleco_plot(unsigned char x, unsigned char y, unsigned char color) {
    unsigned int off;
    unsigned char bits;
    unsigned char colors;
    if (y >= COLECO_BITMAP_HEIGHT) return;
    off = bitmap_offset(x, y);
    coleco_vdp_set_read_address(COLECO_PATTERN_TABLE + off);
    bits = coleco_vdp_read_byte();
    coleco_vdp_set_write_address(COLECO_PATTERN_TABLE + off);
    coleco_vdp_write_byte(bits | bitmap_mask(x));
    coleco_vdp_set_read_address(COLECO_COLOR_TABLE + off);
    colors = coleco_vdp_read_byte();
    coleco_vdp_set_write_address(COLECO_COLOR_TABLE + off);
    coleco_vdp_write_byte((colors & 15) | ((color & 15) << 4));
}

void coleco_unplot(unsigned char x, unsigned char y) {
    unsigned int off;
    unsigned char bits;
    if (y >= COLECO_BITMAP_HEIGHT) return;
    off = bitmap_offset(x, y);
    coleco_vdp_set_read_address(COLECO_PATTERN_TABLE + off);
    bits = coleco_vdp_read_byte();
    coleco_vdp_set_write_address(COLECO_PATTERN_TABLE + off);
    coleco_vdp_write_byte(bits & ~bitmap_mask(x));
}

unsigned char coleco_point(unsigned char x, unsigned char y) {
    if (y >= COLECO_BITMAP_HEIGHT) return 0;
    coleco_vdp_set_read_address(COLECO_PATTERN_TABLE + bitmap_offset(x, y));
    return (coleco_vdp_read_byte() & bitmap_mask(x)) != 0;
}
