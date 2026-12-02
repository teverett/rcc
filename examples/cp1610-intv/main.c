#include "../../src/rt/intv/intv.h"

static const unsigned char box[8] = {0xFF, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0xFF};

int main() {
    unsigned int end;

    intv_set_color_stack_mode();
    intv_set_border_color(INTV_BLUE);
    intv_set_color_stack(0, INTV_BLACK);
    intv_backtab_fill(intv_cs_grom_word(INTV_GROM_CARD(' '), INTV_WHITE));

    end = intv_print(5, 4, "HELLO WORLD", INTV_YELLOW);

    intv_gram_define(0, &box[0]);
    intv_backtab_poke(7, 9, intv_cs_gram_word(0, INTV_PINK));
    intv_backtab_poke(8, 9, intv_colored_squares_word(INTV_RED, INTV_GREEN, INTV_BLUE, 7));

    intv_mob_set(0, 80 | INTV_MOBX_VISB, 40, intv_mob_attr(0, 1, INTV_CYAN));

    intv_psg_tone(0, 254);
    intv_psg_volume(0, 10);
    intv_psg_mixer(INTV_PSG_TONE_B_OFF | INTV_PSG_TONE_C_OFF | INTV_PSG_NOISE_A_OFF | INTV_PSG_NOISE_B_OFF |
                   INTV_PSG_NOISE_C_OFF);

    intv_enable_display();
    if (end != 115u) return 1;
    return 0;
}
