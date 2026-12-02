#include "../../src/rt/vectrex/vectrex.h"

signed char square[9] = {3, 0, 40, 40, 0, 0, -40, -40, 0};

int main() {
    unsigned char held;
    vectrex_music_start();
    while (1) {
        vectrex_music_update(VECTREX_MUSIC_POWER_ON);
        vectrex_wait_recal();
        vectrex_do_sound();
        vectrex_read_buttons();
        held = vectrex_buttons_held();
        vectrex_intensity(held & VECTREX_JOY1_BUTTON1 ? 0xFF : 0x7F);
        vectrex_print_str(-60, 60, "HELLO VECTREX");
        vectrex_moveto(-20, -20);
        vectrex_draw_vlc(&square[0]);
    }
    return 0;
}
