#include "../../src/rt/gamegear/gamegear.h"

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
    gg_vdp_init();
    gg_vdp_set_color(0, gg_rgb(0, 0, 4));
    gg_vdp_set_color(1, gg_rgb(15, 15, 0));
    gg_vdp_set_tile_pattern(1, &block);
    i = 0;
    while (i < 20) {
        gg_vdp_set_tile(6 + i, 12, 1);
        drawn = drawn + 1;
        i = i + 1;
    }
    gg_sound_tone(0, gg_sound_period(440));
    gg_sound_volume(0, 4);
    gg_sound_stereo(255);
    return drawn;
}
