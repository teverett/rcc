#include "atari5200.h"

// BIOS zero-page cells (see atari5200.h).
#define RTCLOK_LO *(unsigned char *)0x0002u
#define ATRACT *(unsigned char *)0x0004u
#define PCOLR0 0x0008u
#define PADDL0 0x0011u

// GTIA (the 400/800's $D000 chip, at $C000 on the 5200).
#define GTIA_TRIG0 0xC010u
#define GTIA_COLPM0 0xC012u
#define GTIA_CONSOL *(unsigned char *)0xC01Fu

// POKEY (the 400/800's $D200 chip, at $E800 on the 5200). AUDF1/AUDC1 ... AUDF4/AUDC4 are
// POKEY_BASE+0..7.
#define POKEY_BASE 0xE800u
#define POKEY_AUDCTL *(unsigned char *)0xE808u
#define POKEY_KBCODE *(unsigned char *)0xE809u
#define POKEY_POTGO *(unsigned char *)0xE80Bu
#define POKEY_SKSTAT *(unsigned char *)0xE80Fu

#define CONSOL_POT_ENABLE 4
#define SKSTAT_KEY_UP 4
#define SKSTAT_SHIFT_UP 8

// KBCODE bits 1-4 to key, as the BIOS's own keypad handler decodes them.
static const unsigned char keypad_codes[16] = {
    ATARI5200_KEY_NONE, ATARI5200_KEY_HASH, 0, ATARI5200_KEY_STAR,
    ATARI5200_KEY_RESET, 9, 8, 7,
    ATARI5200_KEY_PAUSE, 6, 5, 4,
    ATARI5200_KEY_START, 3, 2, 1
};

void atari5200_setcolor(unsigned char index, unsigned char value) {
    if (index < 9) {
        *(unsigned char *)(PCOLR0 + index) = value;
        *(unsigned char *)(GTIA_COLPM0 + index) = value;
    }
}

unsigned char atari5200_trig(unsigned char stick) {
    return (*(unsigned char *)(GTIA_TRIG0 + stick) & 1) == 0;
}

void atari5200_sound(unsigned char channel, unsigned char freq, unsigned char distvol) {
    *(unsigned char *)(POKEY_BASE + channel * 2) = freq;
    *(unsigned char *)(POKEY_BASE + channel * 2 + 1) = distvol;
}

void atari5200_soundoff() {
    unsigned char i;
    i = 0;
    while (i < 4) {
        atari5200_sound(i, 0, 0);
        i = i + 1;
    }
}

void atari5200_potgo() {
    POKEY_POTGO = 0;
}

unsigned char atari5200_pot(unsigned char pot) {
    return *(unsigned char *)(PADDL0 + pot);
}

void atari5200_init() {
    atari5200_soundoff();
    POKEY_AUDCTL = 0;
    GTIA_CONSOL = CONSOL_POT_ENABLE;
}

void atari5200_select(unsigned char stick) {
    GTIA_CONSOL = CONSOL_POT_ENABLE | (stick & 3);
}

unsigned char atari5200_keypad() {
    if (POKEY_SKSTAT & SKSTAT_KEY_UP) {
        return ATARI5200_KEY_NONE;
    }
    return keypad_codes[(POKEY_KBCODE >> 1) & 15];
}

unsigned char atari5200_topbutton() {
    return (POKEY_SKSTAT & SKSTAT_SHIFT_UP) == 0;
}

unsigned char atari5200_frames() {
    return RTCLOK_LO;
}

void atari5200_waitvbl() {
    unsigned char start;
    start = RTCLOK_LO;
    while (RTCLOK_LO == start) {
    }
}

void atari5200_noattract() {
    ATRACT = 0;
}
