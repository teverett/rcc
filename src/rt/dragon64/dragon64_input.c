#include "dragon64.h"

// Key codes by matrix position, row * 8 + column; 0 for SHIFT and the unused row 6 positions.
unsigned char dragon64_keymap[56] = {
    48, 49, 50, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 44, 45, 46, 47,
    64, 65, 66, 67, 68, 69, 70, 71,
    72, 73, 74, 75, 76, 77, 78, 79,
    80, 81, 82, 83, 84, 85, 86, 87,
    88, 89, 90, 94, 10, 8, 9, 32,
    13, 12, 3, 0, 0, 0, 0, 0};

// Shifted codes for rows 0 and 1 (the digits and punctuation).
unsigned char dragon64_shiftmap[16] = {
    48, 33, 34, 35, 36, 37, 38, 39,
    40, 41, 42, 43, 60, 61, 62, 63};

unsigned char dragon64_kbd_column(int col) {
    unsigned char *pa;
    unsigned char *pb;
    unsigned char rows;
    unsigned char idle;
    pa = (unsigned char *)DRAGON64_PIA0_DA;
    pb = (unsigned char *)DRAGON64_PIA0_DB;
    *pb = 255;
    idle = *pa;
    *pb = 255 - (1 << col);
    rows = *pa;
    *pb = 255;
    return (idle & (255 - rows)) & 127;
}

int dragon64_key_down(int row, int col) {
    if (dragon64_kbd_column(col) & (1 << row)) return 1;
    return 0;
}

int dragon64_any_key() {
    int col;
    unsigned char rows;
    col = 0;
    while (col < 8) {
        rows = dragon64_kbd_column(col);
        if (col == 7) rows = rows & 63;
        if (rows != 0) return 1;
        col = col + 1;
    }
    return 0;
}

int dragon64_inkey() {
    int shift;
    int col;
    int row;
    unsigned char rows;
    int code;
    shift = dragon64_key_down(6, 7);
    col = 0;
    while (col < 8) {
        rows = dragon64_kbd_column(col);
        row = 0;
        while (row < 7) {
            if (rows & (1 << row)) {
                code = dragon64_keymap[row * 8 + col];
                if (code != 0) {
                    if (shift && row <= 1) code = dragon64_shiftmap[row * 8 + col];
                    return code;
                }
            }
            row = row + 1;
        }
        col = col + 1;
    }
    return 0;
}

int dragon64_getkey() {
    int key;
    key = 0;
    while (key == 0) key = dragon64_inkey();
    while (dragon64_any_key()) {
    }
    return key;
}

int dragon64_joystick(int axis) {
    unsigned char *dac;
    unsigned char *cra;
    unsigned char *crb;
    unsigned char *snd;
    unsigned char *pa;
    unsigned char save_dac;
    unsigned char save_cra;
    unsigned char save_crb;
    unsigned char save_snd;
    int value;
    int bit;
    int trial;
    dac = (unsigned char *)DRAGON64_PIA1_DA;
    cra = (unsigned char *)DRAGON64_PIA0_CRA;
    crb = (unsigned char *)DRAGON64_PIA0_CRB;
    snd = (unsigned char *)DRAGON64_PIA1_CRB;
    pa = (unsigned char *)DRAGON64_PIA0_DA;
    save_dac = *dac;
    save_cra = *cra;
    save_crb = *crb;
    save_snd = *snd;
    *snd = (save_snd | 48) & 247;
    if (axis & 1) {
        *cra = save_cra | 56;
    } else {
        *cra = (save_cra | 48) & 247;
    }
    if (axis & 2) {
        *crb = save_crb | 56;
    } else {
        *crb = (save_crb | 48) & 247;
    }
    value = 0;
    bit = 32;
    while (bit != 0) {
        trial = value | bit;
        *dac = (trial << 2) | (save_dac & 2);
        if (*pa & 128) value = trial;
        bit = bit >> 1;
    }
    *dac = save_dac;
    *cra = save_cra;
    *crb = save_crb;
    *snd = save_snd;
    return value;
}

int dragon64_button(int n) {
    unsigned char *pa;
    unsigned char *pb;
    pa = (unsigned char *)DRAGON64_PIA0_DA;
    pb = (unsigned char *)DRAGON64_PIA0_DB;
    *pb = 255;
    if ((*pa & (1 << n)) == 0) return 1;
    return 0;
}
