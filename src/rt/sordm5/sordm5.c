#include "sordm5.h"

// Staging cell for a port I/O instruction's own byte - see sordm5.h's own header comment for
// why this can't just be a local/parameter.
unsigned char rt_a;

void sordm5_vdp_write_byte(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [16], a  ; VDP data port, $10
    }
}

unsigned char sordm5_vdp_read_byte() {
    asm {
        in a, [16]  ; VDP data port, $10
        ld [g_rt_a], a
    }
    return rt_a;
}

void sordm5_vdp_out_ctrl(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [17], a  ; VDP control/status port, $11
    }
}

unsigned char sordm5_vdp_in_ctrl() {
    asm {
        in a, [17]  ; VDP control/status port, $11
        ld [g_rt_a], a
    }
    return rt_a;
}

void sordm5_vdp_write_reg(unsigned char reg, unsigned char value) {
    sordm5_vdp_out_ctrl(value);
    sordm5_vdp_out_ctrl(reg | 128);
}

void sordm5_vdp_set_write_address(unsigned int addr) {
    sordm5_vdp_out_ctrl(addr & 255);
    sordm5_vdp_out_ctrl(((addr >> 8) & 63) | 64);
}

void sordm5_vdp_set_read_address(unsigned int addr) {
    sordm5_vdp_out_ctrl(addr & 255);
    sordm5_vdp_out_ctrl((addr >> 8) & 63);
}

unsigned char sordm5_keyboard_row(unsigned char row) {
    // Port = $30 + row (Y0-Y6) - a runtime value, so this needs the Z80's own IN A,(C) rather
    // than IN A,(n)'s literal port byte; B is cleared first since IN/OUT (C) puts the whole BC
    // pair on the address bus and a real M5 port decoder only ever looks at the low 8 bits
    // anyway (same reasoning as every other port-mapped rt/ library's own IN A,(n)/OUT (n),A
    // use, just via the register form here).
    rt_a = 48 + row;
    asm {
        ld a, [g_rt_a]
        ld c, a
        ld b, 0
        in a, [c]
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char sordm5_joystick() {
    asm {
        in a, [55]  ; joystick port, $37
        ld [g_rt_a], a
    }
    return rt_a;
}

void sordm5_out_sound(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [32], a  ; SN76489 write port, $20
    }
}
