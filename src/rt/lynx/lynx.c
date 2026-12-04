#include "lynx.h"

// Staging cell for a port I/O instruction's own byte - see lynx.h's own header comment for why
// this can't just be a local/parameter.
unsigned char rt_a;

void lynx_crtc_select(unsigned char reg) {
    rt_a = reg;
    asm {
        ld a, [g_rt_a]
        out [134], a  ; CRTC address/status port, $86
    }
}

void lynx_crtc_write(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [135], a  ; CRTC data port, $87
    }
}

unsigned char lynx_crtc_read() {
    asm {
        in a, [135]  ; CRTC data port, $87
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char lynx_crtc_status() {
    asm {
        in a, [134]  ; CRTC address/status port, $86
        ld [g_rt_a], a
    }
    return rt_a;
}

void lynx_crtc_write_reg(unsigned char reg, unsigned char value) {
    lynx_crtc_select(reg);
    lynx_crtc_write(value);
}

unsigned char lynx_crtc_read_reg(unsigned char reg) {
    lynx_crtc_select(reg);
    return lynx_crtc_read();
}

unsigned char lynx_kbd_line(unsigned char line) {
    rt_a = line;
    asm {
        ld a, [g_rt_a]
        ld b, a
        ld c, 128   ; every LINE0-LINE9 port shares this low byte ($x80); B picks the line
        in a, [c]
        ld [g_rt_a], a
    }
    return rt_a;
}

void lynx_sound_write(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [132], a  ; sound DAC port, $84
    }
}
