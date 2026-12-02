#include "ti994a.h"

void ti_set_tile_colors(unsigned char group, unsigned char fg, unsigned char bg) {
    ti_vdp_set_write_address(TI_COLOR_TABLE + (group & 31));
    ti_vdp_write_data(((fg & 15) << 4) | (bg & 15));
}

void ti_set_tile_pattern(unsigned char tile, unsigned char *rows) {
    unsigned int addr;
    addr = tile;
    ti_vdp_write(TI_PATTERN_TABLE + (addr << 3), rows, 8);
}

void ti_sprite_set(unsigned char n, unsigned char x, unsigned char y, unsigned char pattern,
                       unsigned char color) {
    unsigned int addr;
    addr = n & 31;
    ti_vdp_set_write_address(TI_SPRITE_ATTR_TABLE + (addr << 2));
    ti_vdp_write_data(y);
    ti_vdp_write_data(x);
    ti_vdp_write_data(pattern);
    ti_vdp_write_data(color & 143);
}

void ti_sprite_move(unsigned char n, unsigned char x, unsigned char y) {
    unsigned int addr;
    addr = n & 31;
    ti_vdp_set_write_address(TI_SPRITE_ATTR_TABLE + (addr << 2));
    ti_vdp_write_data(y);
    ti_vdp_write_data(x);
}

void ti_sprite_end(unsigned char n) {
    unsigned int addr;
    addr = n & 31;
    ti_vdp_set_write_address(TI_SPRITE_ATTR_TABLE + (addr << 2));
    ti_vdp_write_data(TI_SPRITE_END_Y);
}

void ti_sprite_pattern(unsigned char pattern, unsigned char *rows, unsigned int count) {
    unsigned int addr;
    addr = pattern;
    ti_vdp_write(TI_SPRITE_PATTERN_TABLE + (addr << 3), rows, count);
}

void ti_sprite_size(unsigned char large, unsigned char magnify) {
    unsigned char flags;
    flags = ti_vdp_reg1() & 124;
    if (large) flags = flags | 2;
    if (magnify) flags = flags | 1;
    ti_vdp_set_reg1(flags);
}
