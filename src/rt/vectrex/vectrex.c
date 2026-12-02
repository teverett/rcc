#include "vectrex.h"

// Cells the `asm` blocks load BIOS register arguments from and store results to (g_<name> is
// the backend's label for a global, see M6809Codegen.h's label()).
unsigned char vectrex_arg_a;
unsigned char vectrex_arg_b;
signed char *vectrex_arg_list;
unsigned char *vectrex_arg_tune;
char *vectrex_arg_str;
unsigned char vectrex_ret_a;

void vectrex_wait_recal() {
    asm {
        lda 208
        tfr a,dp
        jsr [0xF192]
    }
}

unsigned vectrex_frame_count() {
    return *(unsigned *)0xC825u;
}

void vectrex_reset0ref() {
    asm {
        lda 208
        tfr a,dp
        jsr [0xF354]
    }
}

void vectrex_intensity(unsigned char level) {
    vectrex_arg_a = level;
    asm {
        lda 208
        tfr a,dp
        lda [g_vectrex_arg_a]
        jsr [0xF2AB]
    }
}

void vectrex_set_scale(unsigned char scale) {
    *(unsigned char *)0xD004u = scale;
}

void vectrex_set_dot_dwell(unsigned char dwell) {
    *(unsigned char *)0xC828u = dwell;
}

void vectrex_moveto(signed char x, signed char y) {
    vectrex_arg_a = y;
    vectrex_arg_b = x;
    asm {
        lda 208
        tfr a,dp
        lda [g_vectrex_arg_a]
        ldb [g_vectrex_arg_b]
        jsr [0xF312]
    }
}

void vectrex_dot(signed char x, signed char y) {
    vectrex_arg_a = y;
    vectrex_arg_b = x;
    asm {
        lda 208
        tfr a,dp
        lda [g_vectrex_arg_a]
        ldb [g_vectrex_arg_b]
        jsr [0xF2C3]
    }
}

void vectrex_draw_line(signed char x, signed char y) {
    vectrex_arg_a = y;
    vectrex_arg_b = x;
    asm {
        lda 208
        tfr a,dp
        clra
        sta [0xC823]
        lda [g_vectrex_arg_a]
        ldb [g_vectrex_arg_b]
        jsr [0xF3DF]
    }
}

void vectrex_draw_vlc(const signed char *list) {
    vectrex_arg_list = list;
    asm {
        lda 208
        tfr a,dp
        ldx [g_vectrex_arg_list]
        jsr [0xF3CE]
    }
}

void vectrex_moveto_draw_vlc(const signed char *list) {
    vectrex_arg_list = list;
    asm {
        lda 208
        tfr a,dp
        ldx [g_vectrex_arg_list]
        jsr [0xF3AD]
    }
}

void vectrex_text_size(signed char height, unsigned char width) {
    *(signed char *)0xC82Au = height;
    *(unsigned char *)0xC82Bu = width;
}

void vectrex_print_str(signed char x, signed char y, const char *s) {
    char buf[33];
    int i;
    i = 0;
    while (i < VECTREX_TEXT_MAX && s[i] != 0) {
        buf[i] = s[i];
        i = i + 1;
    }
    buf[i] = -128;
    vectrex_arg_str = &buf[0];
    vectrex_arg_a = y;
    vectrex_arg_b = x;
    asm {
        pshs u,y
        lda 208
        tfr a,dp
        ldu [g_vectrex_arg_str]
        lda [g_vectrex_arg_a]
        ldb [g_vectrex_arg_b]
        jsr [0xF37A]
        puls u,y
    }
}

unsigned char vectrex_read_buttons() {
    asm {
        lda 208
        tfr a,dp
        jsr [0xF1BA]
        sta [g_vectrex_ret_a]
    }
    return vectrex_ret_a;
}

unsigned char vectrex_buttons_held() {
    return *(unsigned char *)0xC80Fu;
}

void vectrex_read_joysticks() {
    asm {
        lda 208
        tfr a,dp
        jsr [0xF1F8]
    }
}

void vectrex_read_joysticks_analog() {
    asm {
        lda 208
        tfr a,dp
        jsr [0xF1F5]
    }
}

signed char vectrex_joy1_x() {
    return *(signed char *)0xC81Bu;
}

signed char vectrex_joy1_y() {
    return *(signed char *)0xC81Cu;
}

signed char vectrex_joy2_x() {
    return *(signed char *)0xC81Du;
}

signed char vectrex_joy2_y() {
    return *(signed char *)0xC81Eu;
}

void vectrex_sound_byte(unsigned char reg, unsigned char value) {
    vectrex_arg_a = reg;
    vectrex_arg_b = value;
    asm {
        lda 208
        tfr a,dp
        lda [g_vectrex_arg_a]
        ldb [g_vectrex_arg_b]
        jsr [0xF256]
    }
}

void vectrex_sound_off() {
    asm {
        lda 208
        tfr a,dp
        jsr [0xF272]
        clra
        sta [0xC856]
    }
}

void vectrex_music_start() {
    *(unsigned char *)0xC856u = 1;
}

void vectrex_music_update(const unsigned char *tune) {
    vectrex_arg_tune = tune;
    asm {
        pshs u,y
        lda 200
        tfr a,dp
        ldu [g_vectrex_arg_tune]
        jsr [0xF687]
        lda 208
        tfr a,dp
        puls u,y
    }
}

void vectrex_do_sound() {
    asm {
        pshs u
        lda 208
        tfr a,dp
        jsr [0xF289]
        puls u
    }
}

unsigned char vectrex_music_playing() {
    return *(unsigned char *)0xC856u;
}

unsigned char vectrex_random() {
    asm {
        jsr [0xF517]
        sta [g_vectrex_ret_a]
    }
    return vectrex_ret_a;
}
