#include "c64.h"

unsigned char rt_a;
unsigned char rt_x;
unsigned char rt_y;
unsigned char rt_carry;
unsigned int rt_vec;

unsigned char c64_kernal(unsigned int addr, unsigned char a, unsigned char x, unsigned char y,
                         unsigned char carry) {
    rt_vec = addr;
    rt_a = a;
    rt_x = x;
    rt_y = y;
    rt_carry = carry;
    // The KERNAL routine returns to the instruction after `jsr c64_k_call`, which jumps
    // through rt_vec; lda/ldx/ldy and sta/stx/sty leave the carry flag alone.
    asm {
        lda g_rt_carry
        beq c64_k_clear
        sec
        jmp c64_k_load
c64_k_clear:
        clc
c64_k_load:
        lda g_rt_a
        ldx g_rt_x
        ldy g_rt_y
        jsr c64_k_call
        sta g_rt_a
        stx g_rt_x
        sty g_rt_y
        bcs c64_k_set
        ldai 0
        jmp c64_k_store
c64_k_set:
        ldai 1
c64_k_store:
        sta g_rt_carry
        jmp c64_k_done
c64_k_call:
        jmpi g_rt_vec
c64_k_done:
    }
    return rt_a;
}

unsigned char c64_kernal_x() {
    return rt_x;
}

unsigned char c64_kernal_y() {
    return rt_y;
}

unsigned char c64_kernal_carry() {
    return rt_carry;
}

void c64_chrout(unsigned char c) {
    rt_a = c;
    asm {
        lda g_rt_a
        jsr 65490  ; CHROUT, $FFD2
    }
}

void c64_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        c64_chrout(s[i]);
        i = i + 1;
    }
}

void c64_crout() {
    c64_chrout(13);
}

void c64_clrscr() {
    c64_chrout(147);
}

void c64_home() {
    c64_chrout(19);
}

// The PETSCII control code that selects each color (PRG, "Screen and color codes").
static const unsigned char color_codes[16] = {144, 5, 28, 159, 156, 30, 31, 158,
                                              129, 149, 150, 151, 152, 153, 154, 155};

void c64_textcolor(unsigned char color) {
    c64_chrout(color_codes[color & 15]);
}

unsigned char c64_getin() {
    asm {
        jsr 65508  ; GETIN, $FFE4
        sta g_rt_a
    }
    return rt_a;
}

unsigned char c64_getch() {
    rt_a = 0;
    while (rt_a == 0) {
        rt_a = c64_getin();
    }
    return rt_a;
}

unsigned char c64_checkstop() {
    asm {
        jsr 65505  ; STOP, $FFE1 - sets the Z flag if RUN/STOP is down
        beq c64_stop_pressed
        ldai 0
        jmp c64_stop_done
c64_stop_pressed:
        ldai 1
c64_stop_done:
        sta g_rt_a
    }
    return rt_a;
}

unsigned char c64_chrin() {
    asm {
        jsr 65487  ; CHRIN, $FFCF
        sta g_rt_a
    }
    return rt_a;
}

int c64_readline(char *buf, int max) {
    int n;
    unsigned char c;
    n = 0;
    c = c64_chrin();
    while (c != 13) {
        if (n < max) {
            buf[n] = c;
            n = n + 1;
        }
        if ((c64_readst() & C64_ST_EOF) != 0) break;
        c = c64_chrin();
    }
    buf[n] = 0;
    return n;
}

void c64_gotoxy(unsigned char col, unsigned char row) {
    c64_kernal(C64_PLOT, 0, row, col, 0);
}

unsigned char c64_wherex() {
    c64_kernal(C64_PLOT, 0, 0, 0, 1);
    return rt_y;
}

unsigned char c64_wherey() {
    c64_kernal(C64_PLOT, 0, 0, 0, 1);
    return rt_x;
}

unsigned char c64_screen_cols() {
    c64_kernal(C64_SCREEN, 0, 0, 0, 0);
    return rt_x;
}

unsigned char c64_screen_rows() {
    c64_kernal(C64_SCREEN, 0, 0, 0, 0);
    return rt_y;
}

unsigned char c64_readst() {
    return c64_kernal(C64_READST, 0, 0, 0, 0);
}
