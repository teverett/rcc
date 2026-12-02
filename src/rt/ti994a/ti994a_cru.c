#include "ti994a.h"

// A C expression can't name a CRU bit, so each SBO/SBZ/TB below takes its base address from R12,
// loaded from this RAM global (twice the bit number, the CRU's own address form), and TB's result
// comes back through ti_rt_bit.
unsigned int ti_rt_r12;
unsigned int ti_rt_bit;

void ti_cru_write_bit(unsigned int bit, unsigned char value) {
    ti_rt_r12 = bit << 1;
    if (value) {
        asm {
            mov [g_ti_rt_r12], r12
            sbo 0
        }
    } else {
        asm {
            mov [g_ti_rt_r12], r12
            sbz 0
        }
    }
}

unsigned char ti_cru_read_bit(unsigned int bit) {
    ti_rt_r12 = bit << 1;
    ti_rt_bit = 0;
    asm {
        mov [g_ti_rt_r12], r12
        tb 0
        jne ti_cru_read_bit_zero
        inc [g_ti_rt_bit]
ti_cru_read_bit_zero:
    }
    return ti_rt_bit;
}

// --- Keyboard and joysticks -----------------------------------------------------------------

#define CRU_MODE 0
#define CRU_INT3 3
#define CRU_INT7 7
#define CRU_COLUMN 18
#define CRU_ALPHA 21
#define CRU_CS1_MOTOR 22
#define CRU_AUDIO_GATE 24
#define CRU_TAPE_OUT 25
#define CRU_TAPE_IN 27

void ti_key_select_column(unsigned char col) {
    ti_cru_write_bit(CRU_MODE, 0);
    ti_cru_write_bit(CRU_ALPHA, 1);
    ti_cru_write_bit(CRU_COLUMN, col & 1);
    ti_cru_write_bit(CRU_COLUMN + 1, col & 2);
    ti_cru_write_bit(CRU_COLUMN + 2, col & 4);
}

unsigned char ti_key_row() {
    unsigned char bits;
    unsigned char n;
    bits = 0;
    n = 0;
    while (n < 8) {
        if (ti_cru_read_bit(CRU_INT3 + n)) bits = bits | (1 << n);
        n = n + 1;
    }
    return bits;
}

unsigned char ti_key_down(unsigned char col, unsigned char row) {
    ti_key_select_column(col);
    return ti_cru_read_bit(CRU_INT3 + (row & 7)) == 0;
}

unsigned char ti_any_key_down() {
    unsigned char col;
    col = 0;
    while (col < 6) {
        ti_key_select_column(col);
        if (ti_key_row() != 255) return 1;
        col = col + 1;
    }
    return 0;
}

unsigned char ti_alpha_lock() {
    unsigned char down;
    ti_key_select_column(0);
    ti_cru_write_bit(CRU_ALPHA, 0);
    down = ti_cru_read_bit(CRU_INT7) == 0;
    ti_cru_write_bit(CRU_ALPHA, 1);
    return down;
}

unsigned char ti_key_modifiers() {
    unsigned char row;
    unsigned char mods;
    ti_key_select_column(0);
    row = ti_key_row();
    mods = 0;
    if ((row & 16) == 0) mods = mods | TI_MOD_FCTN;
    if ((row & 32) == 0) mods = mods | TI_MOD_SHIFT;
    if ((row & 64) == 0) mods = mods | TI_MOD_CTRL;
    if (ti_alpha_lock()) mods = mods | TI_MOD_ALPHA_LOCK;
    return mods;
}

// ASCII codes indexed by column * 8 + row, in the order ti_key_row()'s header comment lists the
// keys; 0 marks a modifier or an unused position.
unsigned char ti_key_plain[48] = {
    61, 32, 13, 0, 0, 0, 0, 0,
    46, 108, 111, 57, 50, 115, 119, 120,
    44, 107, 105, 56, 51, 100, 101, 99,
    109, 106, 117, 55, 52, 102, 114, 118,
    110, 104, 121, 54, 53, 103, 116, 98,
    47, 59, 112, 48, 49, 97, 113, 122
};

unsigned char ti_key_shifted[48] = {
    43, 32, 13, 0, 0, 0, 0, 0,
    62, 76, 79, 40, 64, 83, 87, 88,
    60, 75, 73, 42, 35, 68, 69, 67,
    77, 74, 85, 38, 36, 70, 82, 86,
    78, 72, 89, 94, 37, 71, 84, 66,
    45, 58, 80, 41, 33, 65, 81, 90
};

unsigned char ti_key_ascii() {
    unsigned char mods;
    unsigned char col;
    unsigned char n;
    unsigned char row;
    unsigned char c;
    mods = ti_key_modifiers();
    col = 0;
    while (col < 6) {
        ti_key_select_column(col);
        row = ti_key_row();
        n = 0;
        while (n < 8) {
            c = ti_key_plain[col * 8 + n];
            if (c != 0 && (row & (1 << n)) == 0) {
                if (mods & TI_MOD_SHIFT) return ti_key_shifted[col * 8 + n];
                if ((mods & TI_MOD_ALPHA_LOCK) && c >= 'a' && c <= 'z') return c - 32;
                return c;
            }
            n = n + 1;
        }
        col = col + 1;
    }
    return 0;
}

unsigned char ti_joystick(unsigned char player) {
    ti_key_select_column(6 + (player & 1));
    return ~ti_key_row() & 31;
}

// --- Cassette -----------------------------------------------------------------------------

void ti_cassette_motor(unsigned char unit, unsigned char on) {
    if (unit == 2) {
        ti_cru_write_bit(CRU_CS1_MOTOR + 1, on);
    } else {
        ti_cru_write_bit(CRU_CS1_MOTOR, on);
    }
}

void ti_cassette_audio_gate(unsigned char on) { ti_cru_write_bit(CRU_AUDIO_GATE, on); }

void ti_cassette_write(unsigned char level) { ti_cru_write_bit(CRU_TAPE_OUT, level); }

unsigned char ti_cassette_read() { return ti_cru_read_bit(CRU_TAPE_IN); }

// --- TMS9901 timer ---------------------------------------------------------------------------

// In clock mode (bit 0 set), bits 1-14 write the timer's start value and read the value latched
// when clock mode was entered.

void ti_timer_start(unsigned int count) {
    unsigned char n;
    ti_cru_write_bit(CRU_MODE, 1);
    n = 0;
    while (n < 14) {
        ti_cru_write_bit(1 + n, (count >> n) & 1);
        n = n + 1;
    }
    ti_cru_write_bit(CRU_MODE, 0);
}

unsigned int ti_timer_read() {
    unsigned int value;
    unsigned char n;
    ti_cru_write_bit(CRU_MODE, 1);
    value = 0;
    n = 0;
    while (n < 14) {
        if (ti_cru_read_bit(1 + n)) value = value | (1 << n);
        n = n + 1;
    }
    ti_cru_write_bit(CRU_MODE, 0);
    return value;
}
