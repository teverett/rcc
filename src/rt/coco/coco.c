#include "coco.h"

// coco_putchar()/coco_print()'s cursor; coco_putc()/coco_puts() don't use it.
int coco_cursor_row;
int coco_cursor_col;

void coco_cls() {
    unsigned char *v;
    int i;
    v = (unsigned char *)COCO_VIDEO_BASE;
    i = 0;
    while (i < COCO_COLS * COCO_ROWS) {
        v[i] = 96;
        i = i + 1;
    }
    coco_cursor_row = 0;
    coco_cursor_col = 0;
}

void coco_putraw(int row, int col, unsigned char code) {
    unsigned char *v;
    v = (unsigned char *)COCO_VIDEO_BASE;
    v[row * COCO_COLS + col] = code;
}

unsigned char coco_getraw(int row, int col) {
    unsigned char *v;
    v = (unsigned char *)COCO_VIDEO_BASE;
    return v[row * COCO_COLS + col];
}

void coco_putc(int row, int col, unsigned char c) {
    c = c & 127;
    if (c >= 96) {
        coco_putraw(row, col, c & 31);
    } else {
        coco_putraw(row, col, (c & 63) | 64);
    }
}

void coco_puts(int row, int col, char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        coco_putc(row, col + i, s[i]);
        i = i + 1;
    }
}

void coco_gotoxy(int row, int col) {
    coco_cursor_row = row;
    coco_cursor_col = col;
}

void coco_scroll() {
    unsigned char *v;
    int i;
    v = (unsigned char *)COCO_VIDEO_BASE;
    i = 0;
    while (i < COCO_COLS * (COCO_ROWS - 1)) {
        v[i] = v[i + COCO_COLS];
        i = i + 1;
    }
    while (i < COCO_COLS * COCO_ROWS) {
        v[i] = 96;
        i = i + 1;
    }
}

void coco_newline() {
    coco_cursor_col = 0;
    if (coco_cursor_row == COCO_ROWS - 1) {
        coco_scroll();
    } else {
        coco_cursor_row = coco_cursor_row + 1;
    }
}

void coco_putchar(unsigned char c) {
    if (c == 10) {
        coco_newline();
        return;
    }
    coco_putc(coco_cursor_row, coco_cursor_col, c);
    coco_cursor_col = coco_cursor_col + 1;
    if (coco_cursor_col >= COCO_COLS) {
        coco_newline();
    }
}

void coco_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        coco_putchar(s[i]);
        i = i + 1;
    }
}

// The semigraphics-4 bit for element (x, y) within its 2x2 cell.
int coco_sg4_bit(int x, int y) {
    int bit;
    bit = 1;
    if ((x & 1) == 0) bit = 2;
    if ((y & 1) == 0) bit = bit << 2;
    return bit;
}

void coco_set(int x, int y, int color) {
    int row;
    int col;
    unsigned char cell;
    row = y >> 1;
    col = x >> 1;
    cell = coco_getraw(row, col);
    if ((cell & 128) == 0) cell = 128;
    cell = 128 | (((color - 1) & 7) << 4) | (cell & 15) | coco_sg4_bit(x, y);
    coco_putraw(row, col, cell);
}

void coco_reset(int x, int y) {
    int row;
    int col;
    unsigned char cell;
    row = y >> 1;
    col = x >> 1;
    cell = coco_getraw(row, col);
    if ((cell & 128) == 0) {
        cell = 128;
    } else {
        cell = cell & (255 - coco_sg4_bit(x, y));
    }
    coco_putraw(row, col, cell);
}

int coco_point(int x, int y) {
    unsigned char cell;
    cell = coco_getraw(y >> 1, x >> 1);
    if ((cell & 128) == 0) return -1;
    if ((cell & coco_sg4_bit(x, y)) == 0) return 0;
    return ((cell >> 4) & 7) + 1;
}
