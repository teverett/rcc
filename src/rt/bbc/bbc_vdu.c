#include "bbc.h"

void bbc_clg() {
    bbc_oswrch(16);
}

void bbc_bell() {
    bbc_oswrch(7);
}

void bbc_palette(unsigned char logical, unsigned char physical) {
    bbc_oswrch(19);
    bbc_oswrch(logical);
    bbc_oswrch(physical);
    bbc_oswrch(0);
    bbc_oswrch(0);
    bbc_oswrch(0);
}

void bbc_text_window(unsigned char left, unsigned char bottom, unsigned char right, unsigned char top) {
    bbc_oswrch(28);
    bbc_oswrch(left);
    bbc_oswrch(bottom);
    bbc_oswrch(right);
    bbc_oswrch(top);
}

void bbc_graphics_window(int left, int bottom, int right, int top) {
    bbc_oswrch(24);
    bbc_vdu_word(left);
    bbc_vdu_word(bottom);
    bbc_vdu_word(right);
    bbc_vdu_word(top);
}

void bbc_reset_windows() {
    bbc_oswrch(26);
}

void bbc_graphics_origin(int x, int y) {
    bbc_oswrch(29);
    bbc_vdu_word(x);
    bbc_vdu_word(y);
}

void bbc_define_char(unsigned char c, unsigned char *def) {
    int i;
    bbc_oswrch(23);
    bbc_oswrch(c);
    i = 0;
    while (i < 8) {
        bbc_oswrch(def[i]);
        i = i + 1;
    }
}

void bbc_cursor(unsigned char on) {
    int i;
    bbc_oswrch(23);
    bbc_oswrch(1);
    bbc_oswrch(on != 0);
    i = 0;
    while (i < 7) {
        bbc_oswrch(0);
        i = i + 1;
    }
}

void bbc_text_at_graphics(unsigned char on) {
    if (on) {
        bbc_oswrch(5);
    } else {
        bbc_oswrch(4);
    }
}

void bbc_printer(unsigned char on) {
    if (on) {
        bbc_oswrch(2);
    } else {
        bbc_oswrch(3);
    }
}

void bbc_paged_mode(unsigned char on) {
    if (on) {
        bbc_oswrch(14);
    } else {
        bbc_oswrch(15);
    }
}

void bbc_vdu_enable(unsigned char on) {
    if (on) {
        bbc_oswrch(6);
    } else {
        bbc_oswrch(21);
    }
}
