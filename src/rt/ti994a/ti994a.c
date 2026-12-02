#include "ti994a.h"

#define VDP_READ_DATA 34816u    // $8800
#define VDP_READ_STATUS 34818u  // $8802
#define VDP_WRITE_DATA 35840u   // $8C00
#define VDP_WRITE_ADDR 35842u   // $8C02

unsigned char ti_reg1_flags;
unsigned char ti_reg7;
unsigned char ti_cols = TI_COLS;

void ti_vdp_write_data(unsigned char value) {
    *(unsigned char *)VDP_WRITE_DATA = value;
}

unsigned char ti_vdp_read_data() {
    return *(unsigned char *)VDP_READ_DATA;
}

unsigned char ti_vdp_read_status() {
    return *(unsigned char *)VDP_READ_STATUS;
}

void ti_vdp_write_addr(unsigned char value) {
    *(unsigned char *)VDP_WRITE_ADDR = value;
}

void ti_vdp_write_reg(unsigned char reg, unsigned char value) {
    ti_vdp_write_addr(value);
    ti_vdp_write_addr((reg & 7) | 128);
}

void ti_vdp_set_write_address(unsigned int addr) {
    ti_vdp_write_addr(addr & 255);
    ti_vdp_write_addr(((addr >> 8) & 63) | 64);
}

void ti_vdp_set_read_address(unsigned int addr) {
    ti_vdp_write_addr(addr & 255);
    ti_vdp_write_addr((addr >> 8) & 63);
}

void ti_vdp_write(unsigned int addr, unsigned char *src, unsigned int count) {
    unsigned int i;
    ti_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        ti_vdp_write_data(src[i]);
        i = i + 1;
    }
}

void ti_vdp_read(unsigned int addr, unsigned char *dst, unsigned int count) {
    unsigned int i;
    ti_vdp_set_read_address(addr);
    i = 0;
    while (i < count) {
        dst[i] = ti_vdp_read_data();
        i = i + 1;
    }
}

void ti_vdp_fill(unsigned int addr, unsigned char value, unsigned int count) {
    unsigned int i;
    ti_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        ti_vdp_write_data(value);
        i = i + 1;
    }
}

void ti_vdp_set_reg1(unsigned char flags) {
    ti_reg1_flags = flags & 127;
    ti_vdp_write_reg(1, ti_reg1_flags | 128);
}

unsigned char ti_vdp_reg1() { return ti_reg1_flags | 128; }

void ti_display_on() { ti_vdp_set_reg1(ti_reg1_flags | 64); }

void ti_display_off() { ti_vdp_set_reg1(ti_reg1_flags & 191); }

void ti_set_backdrop(unsigned char color) {
    ti_reg7 = (ti_reg7 & 240) | (color & 15);
    ti_vdp_write_reg(7, ti_reg7);
}

void ti_vdp_wait_frame() {
    while ((ti_vdp_read_status() & TI_VDP_FRAME) == 0) {
    }
}

void ti_interrupts_off() {
    asm {
        limi 0
    }
}

static void set_tables() {
    ti_vdp_write_reg(2, 6);    // name table at $1800 ($1800 / $400)
    ti_vdp_write_reg(3, 128);  // color table at $2000 ($2000 / $40)
    ti_vdp_write_reg(4, 0);    // pattern table at $0000
    ti_vdp_write_reg(5, 54);   // sprite attribute table at $1B00 ($1B00 / $80)
    ti_vdp_write_reg(6, 7);    // sprite pattern table at $3800 ($3800 / $800)
}

void ti_vdp_init_text_mode() {
    ti_vdp_set_reg1(0);
    ti_vdp_write_reg(0, 0);
    set_tables();
    ti_reg7 = TI_BLACK;
    ti_vdp_write_reg(7, ti_reg7);
    ti_vdp_fill(TI_COLOR_TABLE, TI_WHITE * 16, 32);
    ti_vdp_load_font();
    ti_cols = TI_COLS;
    ti_display_on();
}

void ti_vdp_init_text40_mode(unsigned char fg, unsigned char bg) {
    ti_vdp_set_reg1(16);
    ti_vdp_write_reg(0, 0);
    set_tables();
    ti_reg7 = ((fg & 15) << 4) | (bg & 15);
    ti_vdp_write_reg(7, ti_reg7);
    ti_vdp_load_font();
    ti_cols = TI_TEXT40_COLS;
    ti_display_on();
}

unsigned char ti_text_cols() { return ti_cols; }

void ti_cls() { ti_vdp_fill(TI_NAME_TABLE_BASE, ' ', ti_cols * TI_ROWS); }

void ti_putc(unsigned char row, unsigned char col, char c) {
    ti_vdp_set_write_address(TI_NAME_TABLE_BASE + row * ti_cols + col);
    ti_vdp_write_data(c);
}

void ti_puts(unsigned char row, unsigned char col, char *s) {
    int i;
    ti_vdp_set_write_address(TI_NAME_TABLE_BASE + row * ti_cols + col);
    i = 0;
    while (s[i] != 0) {
        ti_vdp_write_data(s[i]);
        i = i + 1;
    }
}
