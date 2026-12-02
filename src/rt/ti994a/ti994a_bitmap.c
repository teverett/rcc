#include "ti994a.h"

void ti_vdp_init_bitmap_mode(unsigned char fg, unsigned char bg) {
    unsigned int i;
    ti_vdp_set_reg1(0);
    ti_vdp_write_reg(0, 2);    // Graphics Mode II
    ti_vdp_write_reg(2, 6);    // name table at $1800
    ti_vdp_write_reg(3, 255);  // color table at $2000, all three thirds
    ti_vdp_write_reg(4, 3);    // pattern table at $0000, all three thirds
    ti_vdp_write_reg(5, 54);   // sprite attribute table at $1B00
    ti_vdp_write_reg(6, 7);    // sprite pattern table at $3800
    ti_set_backdrop(bg);
    ti_vdp_set_write_address(TI_NAME_TABLE_BASE);
    i = 0;
    while (i < TI_COLS * TI_ROWS) {
        ti_vdp_write_data(i & 255);
        i = i + 1;
    }
    ti_vdp_fill(TI_PATTERN_TABLE, 0, 6144);
    ti_vdp_fill(TI_COLOR_TABLE, ((fg & 15) << 4) | (bg & 15), 6144);
    ti_display_on();
}

// Offset of the pattern (and color) byte holding pixel (x, y) within its 6KB table: each
// 8-pixel-high row of tiles takes 256 bytes, each tile 8 bytes, one per pixel row.
static unsigned int bitmap_offset(unsigned char x, unsigned char y) {
    unsigned int row;
    row = y & 248;
    return (row << 5) + (x & 248) + (y & 7);
}

static unsigned char bitmap_mask(unsigned char x) { return 128 >> (x & 7); }

void ti_plot(unsigned char x, unsigned char y, unsigned char color) {
    unsigned int off;
    unsigned char bits;
    unsigned char colors;
    if (y >= TI_BITMAP_HEIGHT) return;
    off = bitmap_offset(x, y);
    ti_vdp_set_read_address(TI_PATTERN_TABLE + off);
    bits = ti_vdp_read_data();
    ti_vdp_set_write_address(TI_PATTERN_TABLE + off);
    ti_vdp_write_data(bits | bitmap_mask(x));
    ti_vdp_set_read_address(TI_COLOR_TABLE + off);
    colors = ti_vdp_read_data();
    ti_vdp_set_write_address(TI_COLOR_TABLE + off);
    ti_vdp_write_data((colors & 15) | ((color & 15) << 4));
}

void ti_unplot(unsigned char x, unsigned char y) {
    unsigned int off;
    unsigned char bits;
    if (y >= TI_BITMAP_HEIGHT) return;
    off = bitmap_offset(x, y);
    ti_vdp_set_read_address(TI_PATTERN_TABLE + off);
    bits = ti_vdp_read_data();
    ti_vdp_set_write_address(TI_PATTERN_TABLE + off);
    ti_vdp_write_data(bits & ~bitmap_mask(x));
}

unsigned char ti_point(unsigned char x, unsigned char y) {
    if (y >= TI_BITMAP_HEIGHT) return 0;
    ti_vdp_set_read_address(TI_PATTERN_TABLE + bitmap_offset(x, y));
    return (ti_vdp_read_data() & bitmap_mask(x)) != 0;
}

void ti_vdp_init_multicolor_mode(unsigned char color) {
    unsigned int row;
    unsigned int col;
    ti_vdp_set_reg1(8);        // Multicolor mode
    ti_vdp_write_reg(0, 0);
    ti_vdp_write_reg(2, 6);    // name table at $1800
    ti_vdp_write_reg(4, 0);    // pattern table at $0000
    ti_vdp_write_reg(5, 54);   // sprite attribute table at $1B00
    ti_vdp_write_reg(6, 7);    // sprite pattern table at $3800
    ti_vdp_set_write_address(TI_NAME_TABLE_BASE);
    row = 0;
    while (row < TI_ROWS) {
        col = 0;
        while (col < TI_COLS) {
            ti_vdp_write_data(((row >> 2) << 5) + col);
            col = col + 1;
        }
        row = row + 1;
    }
    ti_vdp_fill(TI_PATTERN_TABLE, ((color & 15) << 4) | (color & 15), 1536);
    ti_display_on();
}

// A name covers 2x2 blocks in each of the 4 tile rows that share it; within its 8 pattern bytes,
// byte (tile row % 4) * 2 holds the upper pair of blocks and the next byte the lower pair, left
// block in the high nibble.
static unsigned int mc_offset(unsigned char x, unsigned char y) {
    unsigned int name;
    name = ((y >> 3) << 5) + (x >> 1);
    return (name << 3) + ((y >> 1) & 3) * 2 + (y & 1);
}

void ti_mc_plot(unsigned char x, unsigned char y, unsigned char color) {
    unsigned int off;
    unsigned char colors;
    if (x >= TI_MC_WIDTH || y >= TI_MC_HEIGHT) return;
    off = TI_PATTERN_TABLE + mc_offset(x, y);
    ti_vdp_set_read_address(off);
    colors = ti_vdp_read_data();
    if (x & 1) {
        colors = (colors & 240) | (color & 15);
    } else {
        colors = (colors & 15) | ((color & 15) << 4);
    }
    ti_vdp_set_write_address(off);
    ti_vdp_write_data(colors);
}

unsigned char ti_mc_point(unsigned char x, unsigned char y) {
    unsigned char colors;
    if (x >= TI_MC_WIDTH || y >= TI_MC_HEIGHT) return 0;
    ti_vdp_set_read_address(TI_PATTERN_TABLE + mc_offset(x, y));
    colors = ti_vdp_read_data();
    if (x & 1) return colors & 15;
    return colors >> 4;
}
