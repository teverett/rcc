#include "oric.h"

int oric_hires_on;

static void copy_bytes(unsigned char *dst, unsigned char *src, int n) {
    int i;
    i = 0;
    while (i < n) {
        dst[i] = src[i];
        i = i + 1;
    }
}

void oric_hires_cls() {
    unsigned char *v;
    int i;
    v = (unsigned char *)ORIC_HIRES_BASE;
    i = 0;
    while (i < ORIC_HIRES_ROW_BYTES * ORIC_HIRES_HEIGHT) {
        v[i] = 64;
        i = i + 1;
    }
}

void oric_hires() {
    copy_bytes((unsigned char *)ORIC_CHARSET_HIRES, (unsigned char *)ORIC_CHARSET_TEXT, ORIC_CHARSET_BYTES);
    oric_hires_cls();
    *(unsigned char *)ORIC_MODE_CELL = ORIC_MODE_HIRES_50HZ;
    oric_hires_on = 1;
}

void oric_text() {
    copy_bytes((unsigned char *)ORIC_CHARSET_TEXT, (unsigned char *)ORIC_CHARSET_HIRES, ORIC_CHARSET_BYTES);
    oric_cls();
    *(unsigned char *)ORIC_MODE_CELL = ORIC_MODE_TEXT_50HZ;
    oric_hires_on = 0;
}

static unsigned char *pixel_cell(int x, int y) {
    return (unsigned char *)ORIC_HIRES_BASE + y * ORIC_HIRES_ROW_BYTES + x / 6;
}

static unsigned char pixel_bit(int x) {
    return 32 >> (x % 6);
}

void oric_pixel(int x, int y, int on) {
    unsigned char *p;
    p = pixel_cell(x, y);
    if (on) {
        *p = *p | 64 | pixel_bit(x);
    } else {
        *p = (*p | 64) & (255 - pixel_bit(x));
    }
}

int oric_pixel_get(int x, int y) {
    unsigned char b;
    b = *pixel_cell(x, y);
    if ((b & 64) == 0) return 0;
    if (b & pixel_bit(x)) return 1;
    return 0;
}

void oric_hires_put(int col, int y, unsigned char b) {
    unsigned char *v;
    v = (unsigned char *)ORIC_HIRES_BASE;
    v[y * ORIC_HIRES_ROW_BYTES + col] = b;
}

void oric_define_char(int alt, unsigned char c, unsigned char *rows) {
    unsigned char *p;
    if (oric_hires_on) {
        p = (unsigned char *)ORIC_CHARSET_HIRES;
    } else {
        p = (unsigned char *)ORIC_CHARSET_TEXT;
    }
    if (alt) p = p + ORIC_CHARSET_ALT_OFFSET;
    copy_bytes(p + c * 8, rows, 8);
}
