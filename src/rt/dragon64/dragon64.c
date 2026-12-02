#include "dragon64.h"

// dragon64_putchar()/dragon64_print()'s cursor; dragon64_putc()/dragon64_puts() don't use it.
int dragon64_cursor_row;
int dragon64_cursor_col;

void dragon64_cls() {
    unsigned char *v;
    int i;
    v = (unsigned char *)DRAGON64_VIDEO_BASE;
    i = 0;
    while (i < DRAGON64_COLS * DRAGON64_ROWS) {
        v[i] = 96;
        i = i + 1;
    }
    dragon64_cursor_row = 0;
    dragon64_cursor_col = 0;
}

void dragon64_putraw(int row, int col, unsigned char code) {
    unsigned char *v;
    v = (unsigned char *)DRAGON64_VIDEO_BASE;
    v[row * DRAGON64_COLS + col] = code;
}

unsigned char dragon64_getraw(int row, int col) {
    unsigned char *v;
    v = (unsigned char *)DRAGON64_VIDEO_BASE;
    return v[row * DRAGON64_COLS + col];
}

void dragon64_putc(int row, int col, unsigned char c) {
    c = c & 127;
    if (c >= 96) {
        dragon64_putraw(row, col, c & 31);
    } else {
        dragon64_putraw(row, col, (c & 63) | 64);
    }
}

void dragon64_puts(int row, int col, char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dragon64_putc(row, col + i, s[i]);
        i = i + 1;
    }
}

void dragon64_gotoxy(int row, int col) {
    dragon64_cursor_row = row;
    dragon64_cursor_col = col;
}

void dragon64_scroll() {
    unsigned char *v;
    int i;
    v = (unsigned char *)DRAGON64_VIDEO_BASE;
    i = 0;
    while (i < DRAGON64_COLS * (DRAGON64_ROWS - 1)) {
        v[i] = v[i + DRAGON64_COLS];
        i = i + 1;
    }
    while (i < DRAGON64_COLS * DRAGON64_ROWS) {
        v[i] = 96;
        i = i + 1;
    }
}

void dragon64_newline() {
    dragon64_cursor_col = 0;
    if (dragon64_cursor_row == DRAGON64_ROWS - 1) {
        dragon64_scroll();
    } else {
        dragon64_cursor_row = dragon64_cursor_row + 1;
    }
}

void dragon64_putchar(unsigned char c) {
    if (c == 10) {
        dragon64_newline();
        return;
    }
    dragon64_putc(dragon64_cursor_row, dragon64_cursor_col, c);
    dragon64_cursor_col = dragon64_cursor_col + 1;
    if (dragon64_cursor_col >= DRAGON64_COLS) {
        dragon64_newline();
    }
}

void dragon64_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dragon64_putchar(s[i]);
        i = i + 1;
    }
}

// The semigraphics-4 bit for element (x, y) within its 2x2 cell.
int dragon64_sg4_bit(int x, int y) {
    int bit;
    bit = 1;
    if ((x & 1) == 0) bit = 2;
    if ((y & 1) == 0) bit = bit << 2;
    return bit;
}

void dragon64_set(int x, int y, int color) {
    int row;
    int col;
    unsigned char cell;
    row = y >> 1;
    col = x >> 1;
    cell = dragon64_getraw(row, col);
    if ((cell & 128) == 0) cell = 128;
    cell = 128 | (((color - 1) & 7) << 4) | (cell & 15) | dragon64_sg4_bit(x, y);
    dragon64_putraw(row, col, cell);
}

void dragon64_reset(int x, int y) {
    int row;
    int col;
    unsigned char cell;
    row = y >> 1;
    col = x >> 1;
    cell = dragon64_getraw(row, col);
    if ((cell & 128) == 0) {
        cell = 128;
    } else {
        cell = cell & (255 - dragon64_sg4_bit(x, y));
    }
    dragon64_putraw(row, col, cell);
}

int dragon64_point(int x, int y) {
    unsigned char cell;
    cell = dragon64_getraw(y >> 1, x >> 1);
    if ((cell & 128) == 0) return -1;
    if ((cell & dragon64_sg4_bit(x, y)) == 0) return 0;
    return ((cell >> 4) & 7) + 1;
}
