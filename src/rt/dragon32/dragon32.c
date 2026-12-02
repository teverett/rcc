#include "dragon32.h"

// dragon32_putchar()/dragon32_print()'s cursor; dragon32_putc()/dragon32_puts() don't use it.
int dragon32_cursor_row;
int dragon32_cursor_col;

void dragon32_cls() {
    unsigned char *v;
    int i;
    v = (unsigned char *)DRAGON32_VIDEO_BASE;
    i = 0;
    while (i < DRAGON32_COLS * DRAGON32_ROWS) {
        v[i] = 96;
        i = i + 1;
    }
    dragon32_cursor_row = 0;
    dragon32_cursor_col = 0;
}

void dragon32_putraw(int row, int col, unsigned char code) {
    unsigned char *v;
    v = (unsigned char *)DRAGON32_VIDEO_BASE;
    v[row * DRAGON32_COLS + col] = code;
}

unsigned char dragon32_getraw(int row, int col) {
    unsigned char *v;
    v = (unsigned char *)DRAGON32_VIDEO_BASE;
    return v[row * DRAGON32_COLS + col];
}

void dragon32_putc(int row, int col, unsigned char c) {
    c = c & 127;
    if (c >= 96) {
        dragon32_putraw(row, col, c & 31);
    } else {
        dragon32_putraw(row, col, (c & 63) | 64);
    }
}

void dragon32_puts(int row, int col, char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dragon32_putc(row, col + i, s[i]);
        i = i + 1;
    }
}

void dragon32_gotoxy(int row, int col) {
    dragon32_cursor_row = row;
    dragon32_cursor_col = col;
}

void dragon32_scroll() {
    unsigned char *v;
    int i;
    v = (unsigned char *)DRAGON32_VIDEO_BASE;
    i = 0;
    while (i < DRAGON32_COLS * (DRAGON32_ROWS - 1)) {
        v[i] = v[i + DRAGON32_COLS];
        i = i + 1;
    }
    while (i < DRAGON32_COLS * DRAGON32_ROWS) {
        v[i] = 96;
        i = i + 1;
    }
}

void dragon32_newline() {
    dragon32_cursor_col = 0;
    if (dragon32_cursor_row == DRAGON32_ROWS - 1) {
        dragon32_scroll();
    } else {
        dragon32_cursor_row = dragon32_cursor_row + 1;
    }
}

void dragon32_putchar(unsigned char c) {
    if (c == 10) {
        dragon32_newline();
        return;
    }
    dragon32_putc(dragon32_cursor_row, dragon32_cursor_col, c);
    dragon32_cursor_col = dragon32_cursor_col + 1;
    if (dragon32_cursor_col >= DRAGON32_COLS) {
        dragon32_newline();
    }
}

void dragon32_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dragon32_putchar(s[i]);
        i = i + 1;
    }
}

// The semigraphics-4 bit for element (x, y) within its 2x2 cell.
int dragon32_sg4_bit(int x, int y) {
    int bit;
    bit = 1;
    if ((x & 1) == 0) bit = 2;
    if ((y & 1) == 0) bit = bit << 2;
    return bit;
}

void dragon32_set(int x, int y, int color) {
    int row;
    int col;
    unsigned char cell;
    row = y >> 1;
    col = x >> 1;
    cell = dragon32_getraw(row, col);
    if ((cell & 128) == 0) cell = 128;
    cell = 128 | (((color - 1) & 7) << 4) | (cell & 15) | dragon32_sg4_bit(x, y);
    dragon32_putraw(row, col, cell);
}

void dragon32_reset(int x, int y) {
    int row;
    int col;
    unsigned char cell;
    row = y >> 1;
    col = x >> 1;
    cell = dragon32_getraw(row, col);
    if ((cell & 128) == 0) {
        cell = 128;
    } else {
        cell = cell & (255 - dragon32_sg4_bit(x, y));
    }
    dragon32_putraw(row, col, cell);
}

int dragon32_point(int x, int y) {
    unsigned char cell;
    cell = dragon32_getraw(y >> 1, x >> 1);
    if ((cell & 128) == 0) return -1;
    if ((cell & dragon32_sg4_bit(x, y)) == 0) return 0;
    return ((cell >> 4) & 7) + 1;
}
