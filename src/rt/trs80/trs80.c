#include "trs80.h"

// trs80_putchar()/trs80_print()'s cursor; trs80_putc()/trs80_puts() don't use it.
int trs80_cursor_row;
int trs80_cursor_col;

void trs80_cls() {
    unsigned char *v;
    int i;
    v = (unsigned char *)TRS80_VIDEO_BASE;
    i = 0;
    while (i < TRS80_COLS * TRS80_ROWS) {
        v[i] = 32;
        i = i + 1;
    }
    trs80_cursor_row = 0;
    trs80_cursor_col = 0;
}

void trs80_putc(int row, int col, unsigned char c) {
    unsigned char *v;
    v = (unsigned char *)TRS80_VIDEO_BASE;
    v[row * TRS80_COLS + col] = c;
}

void trs80_puts(int row, int col, char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        trs80_putc(row, col + i, s[i]);
        i = i + 1;
    }
}

void trs80_gotoxy(int row, int col) {
    trs80_cursor_row = row;
    trs80_cursor_col = col;
}

void trs80_scroll() {
    unsigned char *v;
    int i;
    v = (unsigned char *)TRS80_VIDEO_BASE;
    i = 0;
    while (i < TRS80_COLS * (TRS80_ROWS - 1)) {
        v[i] = v[i + TRS80_COLS];
        i = i + 1;
    }
    while (i < TRS80_COLS * TRS80_ROWS) {
        v[i] = 32;
        i = i + 1;
    }
}

void trs80_newline() {
    trs80_cursor_col = 0;
    if (trs80_cursor_row == TRS80_ROWS - 1) {
        trs80_scroll();
    } else {
        trs80_cursor_row = trs80_cursor_row + 1;
    }
}

void trs80_putchar(unsigned char c) {
    if (c == 10) {
        trs80_newline();
        return;
    }
    trs80_putc(trs80_cursor_row, trs80_cursor_col, c);
    trs80_cursor_col = trs80_cursor_col + 1;
    if (trs80_cursor_col >= TRS80_COLS) {
        trs80_newline();
    }
}

void trs80_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        trs80_putchar(s[i]);
        i = i + 1;
    }
}

unsigned char trs80_key_row(unsigned char row) {
    unsigned int addr;
    unsigned char *k;
    addr = TRS80_KEYBOARD_BASE | (1u << row);
    k = (unsigned char *)addr;
    return *k;
}

unsigned char trs80_any_key_down() {
    unsigned char row;
    row = 0;
    while (row < 8) {
        if (trs80_key_row(row) != 0) {
            return 1;
        }
        row = row + 1;
    }
    return 0;
}

// Rows 0-6 of the keyboard matrix, eight columns each: the keycap's lower legend, then its upper
// (SHIFT) legend. 0 marks a matrix position with no key.
static const unsigned char trs80_keys_plain[56] = {
    64, 65, 66, 67, 68, 69, 70, 71,
    72, 73, 74, 75, 76, 77, 78, 79,
    80, 81, 82, 83, 84, 85, 86, 87,
    88, 89, 90, 0, 0, 0, 0, 0,
    48, 49, 50, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 44, 45, 46, 47,
    13, 31, 1, 91, 10, 8, 9, 32
};
static const unsigned char trs80_keys_shifted[56] = {
    64, 65, 66, 67, 68, 69, 70, 71,
    72, 73, 74, 75, 76, 77, 78, 79,
    80, 81, 82, 83, 84, 85, 86, 87,
    88, 89, 90, 0, 0, 0, 0, 0,
    48, 33, 34, 35, 36, 37, 38, 39,
    40, 41, 42, 43, 60, 61, 62, 63,
    13, 31, 1, 91, 10, 8, 9, 32
};

unsigned char trs80_shift_down() {
    if ((trs80_key_row(7) & 3) != 0) {
        return 1;
    }
    return 0;
}

unsigned char trs80_key_ascii() {
    unsigned char row;
    unsigned char col;
    unsigned char bits;
    unsigned char shift;
    unsigned char code;
    shift = trs80_shift_down();
    row = 0;
    while (row < 7) {
        bits = trs80_key_row(row);
        col = 0;
        while (col < 8) {
            if ((bits & (1 << col)) != 0) {
                if (shift) {
                    code = trs80_keys_shifted[row * 8 + col];
                } else {
                    code = trs80_keys_plain[row * 8 + col];
                }
                if (code != 0) {
                    return code;
                }
            }
            col = col + 1;
        }
        row = row + 1;
    }
    return 0;
}

unsigned char trs80_wait_key() {
    unsigned char code;
    code = trs80_key_ascii();
    while (code == 0) {
        code = trs80_key_ascii();
    }
    return code;
}

static unsigned char *trs80_pixel_cell(int x, int y) {
    unsigned char *v;
    v = (unsigned char *)TRS80_VIDEO_BASE;
    return v + (y / 3) * TRS80_COLS + (x >> 1);
}

static unsigned char trs80_pixel_bit(int x, int y) {
    return 1 << ((y % 3) * 2 + (x & 1));
}

void trs80_set_pixel(int x, int y) {
    unsigned char *cell;
    unsigned char old;
    cell = trs80_pixel_cell(x, y);
    old = *cell;
    if ((old & 192) != 128) {
        old = 128;
    }
    *cell = old | trs80_pixel_bit(x, y);
}

void trs80_reset_pixel(int x, int y) {
    unsigned char *cell;
    unsigned char old;
    cell = trs80_pixel_cell(x, y);
    old = *cell;
    if ((old & 192) != 128) {
        old = 128;
    }
    *cell = old & (255 - trs80_pixel_bit(x, y));
}

unsigned char trs80_point(int x, int y) {
    unsigned char old;
    old = *trs80_pixel_cell(x, y);
    if ((old & 192) != 128) {
        return 0;
    }
    if ((old & trs80_pixel_bit(x, y)) != 0) {
        return 1;
    }
    return 0;
}

// A C expression can't name an I/O port, so the OUT below takes its byte from this global.
unsigned char trs80_rt_a;

void trs80_cassette_out(unsigned char level) {
    trs80_rt_a = level & 3;
    asm {
        ld a, [g_trs80_rt_a]
        out [255], a  ; $FF - cassette output latch
    }
}
