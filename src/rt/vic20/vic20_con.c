#include "vic20.h"

unsigned char con_a;
unsigned char con_x;
unsigned char con_y;

void v20_home() {
    v20_chrout(19);
}

// The PETSCII control code the screen editor maps to each color (its COLORTBL at $E921).
static const unsigned char color_codes[8] = {144, 5, 28, 159, 156, 30, 31, 158};

void v20_textcolor(unsigned char color) {
    v20_chrout(color_codes[color & 7]);
}

void v20_reverse(unsigned char on) {
    if (on) {
        v20_chrout(18);
    } else {
        v20_chrout(146);
    }
}

unsigned char v20_chrin() {
    asm {
        jsr 65487  ; CHRIN, $FFCF
        sta g_con_a
    }
    return con_a;
}

int v20_readline(char *buf, int max) {
    int n;
    unsigned char c;
    n = 0;
    c = v20_chrin();
    while (c != 13) {
        if (n < max) {
            buf[n] = c;
            n = n + 1;
        }
        if ((v20_readst() & V20_ST_EOF) != 0) break;
        c = v20_chrin();
    }
    buf[n] = 0;
    return n;
}

// PLOT takes and returns the row in X and the column in Y; carry clear sets, carry set reads.
void v20_gotoxy(unsigned char col, unsigned char row) {
    con_x = row;
    con_y = col;
    asm {
        ldx g_con_x
        ldy g_con_y
        clc
        jsr 0xFFF0  ; PLOT
    }
}

static void plot_read() {
    asm {
        sec
        jsr 0xFFF0  ; PLOT
        stx g_con_x
        sty g_con_y
    }
}

unsigned char v20_wherex() {
    plot_read();
    return con_y;
}

unsigned char v20_wherey() {
    plot_read();
    return con_x;
}

// SCREEN returns the columns in X and the rows in Y.
static void screen_size() {
    asm {
        jsr 0xFFED  ; SCREEN
        stx g_con_x
        sty g_con_y
    }
}

unsigned char v20_screen_cols() {
    screen_size();
    return con_x;
}

unsigned char v20_screen_rows() {
    screen_size();
    return con_y;
}

unsigned char v20_readst() {
    asm {
        jsr 0xFFB7  ; READST
        sta g_con_a
    }
    return con_a;
}
