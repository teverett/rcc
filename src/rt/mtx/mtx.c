#include "mtx.h"

// Staging cell for a port I/O instruction's own byte - see mtx.h's own header comment for why
// this can't just be a local/parameter.
unsigned char rt_a;

void mtx_vdp_write_byte(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [1], a  ; VDP data port, $01
    }
}

unsigned char mtx_vdp_read_byte() {
    asm {
        in a, [1]  ; VDP data port, $01
        ld [g_rt_a], a
    }
    return rt_a;
}

void mtx_vdp_out_ctrl(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [2], a  ; VDP control/status port, $02
    }
}

unsigned char mtx_vdp_in_ctrl() {
    asm {
        in a, [2]  ; VDP control/status port, $02
        ld [g_rt_a], a
    }
    return rt_a;
}

void mtx_vdp_write_reg(unsigned char reg, unsigned char value) {
    mtx_vdp_out_ctrl(value);
    mtx_vdp_out_ctrl(reg | 128);
}

void mtx_vdp_set_write_address(unsigned int addr) {
    mtx_vdp_out_ctrl(addr & 255);
    mtx_vdp_out_ctrl(((addr >> 8) & 63) | 64);
}

void mtx_vdp_set_read_address(unsigned int addr) {
    mtx_vdp_out_ctrl(addr & 255);
    mtx_vdp_out_ctrl((addr >> 8) & 63);
}

void mtx_kbd_set_drive(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [5], a  ; keyboard drive/row-select port, $05
    }
}

unsigned char mtx_kbd_sense1() {
    asm {
        in a, [5]  ; keyboard sense port 1, $05
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char mtx_kbd_sense2() {
    asm {
        in a, [6]  ; keyboard sense port 2, $06
        ld [g_rt_a], a
    }
    return rt_a;
}

void mtx_out_sound(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [6], a  ; SN76489A write port, $06
    }
}
