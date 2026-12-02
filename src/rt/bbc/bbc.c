#include "bbc.h"

unsigned char rt_a;
unsigned char rt_x;
unsigned char rt_y;
unsigned char rt_carry;

void bbc_oswrch(unsigned char c) {
    rt_a = c;
    asm {
        lda g_rt_a
        jsr 65518  ; OSWRCH, $FFEE
    }
}

void bbc_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        bbc_oswrch(s[i]);
        i = i + 1;
    }
}

void bbc_osasci(unsigned char c) {
    rt_a = c;
    asm {
        lda g_rt_a
        jsr 65507  ; OSASCI, $FFE3
    }
}

void bbc_newline() {
    asm {
        jsr 65511  ; OSNEWL, $FFE7
    }
}

void bbc_vdu_word(int v) {
    bbc_oswrch(v & 255);
    bbc_oswrch((v >> 8) & 255);
}

void bbc_cls() {
    bbc_oswrch(12);
}

void bbc_home() {
    bbc_oswrch(30);
}

void bbc_mode(unsigned char mode) {
    bbc_oswrch(22);
    bbc_oswrch(mode);
}

void bbc_gotoxy(unsigned char x, unsigned char y) {
    bbc_oswrch(31);
    bbc_oswrch(x);
    bbc_oswrch(y);
}

void bbc_textcolour(unsigned char colour) {
    bbc_oswrch(17);
    bbc_oswrch(colour);
}

void bbc_graphicscolour(unsigned char mode, unsigned char colour) {
    bbc_oswrch(18);
    bbc_oswrch(mode);
    bbc_oswrch(colour);
}

void bbc_plot(unsigned char code, int x, int y) {
    bbc_oswrch(25);
    bbc_oswrch(code);
    bbc_vdu_word(x);
    bbc_vdu_word(y);
}

void bbc_move(int x, int y) {
    bbc_plot(4, x, y);
}

void bbc_draw(int x, int y) {
    bbc_plot(5, x, y);
}

unsigned char bbc_osbyte(unsigned char a, unsigned char x, unsigned char y) {
    rt_a = a;
    rt_x = x;
    rt_y = y;
    asm {
        lda g_rt_a
        ldx g_rt_x
        ldy g_rt_y
        jsr 65524  ; OSBYTE, $FFF4
        stx g_rt_x
        sty g_rt_y
        ldai 0
        bcc bbc_osbyte_cc
        ldai 1
bbc_osbyte_cc:
        sta g_rt_carry
    }
    return rt_x;
}

unsigned char bbc_osbyte_y() {
    return rt_y;
}

unsigned char bbc_osbyte_carry() {
    return rt_carry;
}

void bbc_set_key_repeat_delay(unsigned char n) {
    bbc_osbyte(11, n, 0);
}

void bbc_set_key_repeat_rate(unsigned char n) {
    bbc_osbyte(12, n, 0);
}

void bbc_flush_buffer_class(unsigned char cls) {
    bbc_osbyte(15, cls, 0);
}

void bbc_wait_vsync() {
    bbc_osbyte(19, 0, 0);
}

void bbc_flush_buffer(unsigned char buf) {
    bbc_osbyte(21, buf, 0);
}

void bbc_clear_escape() {
    bbc_osbyte(124, 0, 0);
}

void bbc_set_escape() {
    bbc_osbyte(125, 0, 0);
}

unsigned char bbc_acknowledge_escape() {
    return bbc_osbyte(126, 0, 0) != 0;
}

unsigned char bbc_escape_flag;

unsigned char bbc_escape_pending() {
    asm {
        lda 255  ; MOS escape flag, bit 7 of zero-page &FF
        sta g_bbc_escape_flag
    }
    return (bbc_escape_flag & 128) != 0;
}

// OSBYTE &C8 bit 0 set disables Escape; Y = &FE keeps the other bits.
void bbc_escape_enable(unsigned char on) {
    if (on) {
        bbc_osbyte(200, 0, 254);
    } else {
        bbc_osbyte(200, 1, 254);
    }
}

void bbc_escape_as_ascii(unsigned char on) {
    bbc_osbyte(229, on != 0, 0);
}

unsigned char bbc_osrdch() {
    asm {
        jsr 65504  ; OSRDCH, $FFE0
        sta g_rt_a
        ldai 0
        bcc bbc_osrdch_cc
        ldai 1
bbc_osrdch_cc:
        sta g_rt_carry
    }
    return rt_a;
}

unsigned char bbc_getch() {
    return bbc_osrdch();
}

unsigned char bbc_osrdch_error() {
    return rt_carry;
}

unsigned char bbc_cli_buf[80];

void bbc_oscli(char *cmd) {
    int i;
    i = 0;
    while (cmd[i] != 0 && i < 79) {
        bbc_cli_buf[i] = cmd[i];
        i = i + 1;
    }
    bbc_cli_buf[i] = 13;
    asm {
        ldxi g_bbc_cli_buf
        ldyi_hi g_bbc_cli_buf
        jsr 65527  ; OSCLI, $FFF7
    }
}
