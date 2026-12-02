#include "../../src/rt/sms/sms.h"

// A solid block: every pixel colour 1 (bitplane 0 set, bitplanes 1-3 clear).
unsigned char block[32];
unsigned char drawn;

int main() {
    unsigned char i;
    i = 0;
    while (i < 32) {
        block[i] = (i & 3) == 0 ? 255 : 0;
        i = i + 1;
    }
    sms_vdp_init();
    sms_vdp_blank_left_column(1);
    sms_vdp_set_color(0, sms_rgb(0, 0, 1));
    sms_vdp_set_color(1, sms_rgb(3, 3, 0));
    sms_vdp_set_tile_pattern(1, &block);
    i = 0;
    while (i < 32) {
        sms_vdp_set_tile(i, 12, 1);
        drawn = drawn + 1;
        i = i + 1;
    }
    sms_sound_tone(0, sms_sound_period(440));
    sms_sound_volume(0, 4);
    return drawn;
}
