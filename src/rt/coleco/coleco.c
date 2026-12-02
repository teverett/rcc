#include "coleco.h"

// A C expression can't name an I/O port, so each IN/OUT below moves its byte through A, staged
// in this RAM global.
unsigned char rt_a;
static unsigned char reg1_flags;

void coleco_out_vdp_data(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [190], a  ; VDP data port, $BE
    }
}

void coleco_out_vdp_ctrl(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [191], a  ; VDP control/status port, $BF
    }
}

unsigned char coleco_in_vdp_data() {
    asm {
        in a, [190]  ; VDP data port, $BE
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char coleco_in_vdp_ctrl() {
    asm {
        in a, [191]  ; VDP control/status port, $BF
        ld [g_rt_a], a
    }
    return rt_a;
}

void coleco_out_ctrl_keypad_mode() {
    asm {
        out [128], a  ; $80 - keypad mode (any address in $80-$9F)
    }
}

void coleco_out_ctrl_joystick_mode() {
    asm {
        out [192], a  ; $C0 - joystick mode (any address in $C0-$DF)
    }
}

unsigned char coleco_in_ctrl1() {
    asm {
        in a, [252]  ; $FC - controller 1
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char coleco_in_ctrl2() {
    asm {
        in a, [255]  ; $FF - controller 2
        ld [g_rt_a], a
    }
    return rt_a;
}

void coleco_out_sound(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [255], a  ; $FF - SN76489 write port
    }
}

void coleco_vdp_write_reg(unsigned char reg, unsigned char value) {
    coleco_out_vdp_ctrl(value);
    coleco_out_vdp_ctrl(reg | 128);
}

void coleco_vdp_set_write_address(unsigned int addr) {
    coleco_out_vdp_ctrl(addr & 255);
    coleco_out_vdp_ctrl(((addr >> 8) & 63) | 64);
}

void coleco_vdp_set_read_address(unsigned int addr) {
    coleco_out_vdp_ctrl(addr & 255);
    coleco_out_vdp_ctrl((addr >> 8) & 63);
}

void coleco_vdp_write_byte(unsigned char value) { coleco_out_vdp_data(value); }

unsigned char coleco_vdp_read_byte() { return coleco_in_vdp_data(); }

void coleco_vdp_write(unsigned int addr, unsigned char *src, unsigned int count) {
    unsigned int i;
    coleco_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        coleco_out_vdp_data(src[i]);
        i = i + 1;
    }
}

void coleco_vdp_read(unsigned int addr, unsigned char *dst, unsigned int count) {
    unsigned int i;
    coleco_vdp_set_read_address(addr);
    i = 0;
    while (i < count) {
        dst[i] = coleco_in_vdp_data();
        i = i + 1;
    }
}

void coleco_vdp_fill(unsigned int addr, unsigned char value, unsigned int count) {
    unsigned int i;
    coleco_vdp_set_write_address(addr);
    i = 0;
    while (i < count) {
        coleco_out_vdp_data(value);
        i = i + 1;
    }
}

void coleco_vdp_set_reg1(unsigned char flags) {
    reg1_flags = flags & 127;
    coleco_vdp_write_reg(1, reg1_flags | 128);
}

unsigned char coleco_vdp_reg1() { return reg1_flags | 128; }

void coleco_display_on() { coleco_vdp_set_reg1(reg1_flags | 64); }

void coleco_display_off() { coleco_vdp_set_reg1(reg1_flags & 191); }

void coleco_set_backdrop(unsigned char color) { coleco_vdp_write_reg(7, color & 15); }

void coleco_vdp_wait_frame() {
    while ((coleco_in_vdp_ctrl() & COLECO_VDP_FRAME) == 0) {
    }
}

void coleco_vdp_init_text_mode() {
    coleco_vdp_set_reg1(0);
    coleco_vdp_write_reg(0, 0);
    coleco_vdp_write_reg(2, 6);    // name table at $1800 ($1800 / $400)
    coleco_vdp_write_reg(3, 128);  // color table at $2000 ($2000 / $40)
    coleco_vdp_write_reg(4, 0);    // pattern table at $0000
    coleco_vdp_write_reg(5, 54);   // sprite attribute table at $1B00 ($1B00 / $80)
    coleco_vdp_write_reg(6, 7);    // sprite pattern table at $3800 ($3800 / $800)
    coleco_vdp_write_reg(7, COLECO_BLACK);
    coleco_vdp_fill(COLECO_COLOR_TABLE, COLECO_WHITE * 16, 32);
    coleco_display_on();
}

void coleco_cls() { coleco_vdp_fill(COLECO_NAME_TABLE_BASE, ' ', COLECO_COLS * COLECO_ROWS); }

void coleco_putc(unsigned char row, unsigned char col, char c) {
    coleco_vdp_set_write_address(COLECO_NAME_TABLE_BASE + row * COLECO_COLS + col);
    coleco_vdp_write_byte(c);
}

void coleco_puts(unsigned char row, unsigned char col, char *s) {
    int i;
    coleco_vdp_set_write_address(COLECO_NAME_TABLE_BASE + row * COLECO_COLS + col);
    i = 0;
    while (s[i] != 0) {
        coleco_vdp_write_byte(s[i]);
        i = i + 1;
    }
}

unsigned char coleco_controller_read(unsigned char player) {
    coleco_out_ctrl_joystick_mode();
    if (player == 0) return coleco_in_ctrl1();
    return coleco_in_ctrl2();
}
