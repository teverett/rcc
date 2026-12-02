#include "coleco.h"

// Key for each value of a keypad-mode read's low nibble (active low; 15 is no key), from the
// BIOS's own DEC_KBD_TBL, which indexes the same nibble complemented.
static const unsigned char keypad_keys[16] = {
    COLECO_KEY_NONE, 8, 4, 5, COLECO_KEY_NONE, 7, COLECO_KEY_POUND, 2,
    COLECO_KEY_NONE, COLECO_KEY_STAR, 0, 9, 3, 1, 6, COLECO_KEY_NONE};

static unsigned char read_keypad_mode(unsigned char player) {
    unsigned char raw;
    coleco_out_ctrl_keypad_mode();
    if (player == 0) {
        raw = coleco_in_ctrl1();
    } else {
        raw = coleco_in_ctrl2();
    }
    coleco_out_ctrl_joystick_mode();
    return raw;
}

unsigned char coleco_joystick(unsigned char player) {
    return ~coleco_controller_read(player) & (COLECO_UP | COLECO_RIGHT | COLECO_DOWN | COLECO_LEFT | COLECO_FIRE);
}

unsigned char coleco_keypad(unsigned char player) { return keypad_keys[read_keypad_mode(player) & 15]; }

unsigned char coleco_fire2(unsigned char player) { return (read_keypad_mode(player) & 64) == 0; }
