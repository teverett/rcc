#include "coleco.h"

// SN76489 register writes: a latch byte 1 c c t d d d d selects channel cc and its tone (t = 0)
// or attenuation (t = 1) register and writes dddd; a tone period's upper six bits follow in a
// second byte 0 x d d d d d d.

void coleco_sound_tone(unsigned char channel, unsigned int period) {
    coleco_out_sound(128 | ((channel & 3) << 5) | (period & 15));
    coleco_out_sound((period >> 4) & 63);
}

unsigned int coleco_sound_period(unsigned int hz) {
    unsigned long period;
    if (hz == 0) return 1023;
    period = (111861 + hz / 2) / hz;  // 3579545 / 32, rounded
    if (period > 1023) return 1023;
    if (period == 0) return 1;
    return period;
}

void coleco_sound_volume(unsigned char channel, unsigned char attenuation) {
    coleco_out_sound(144 | ((channel & 3) << 5) | (attenuation & 15));
}

void coleco_sound_noise(unsigned char white, unsigned char rate) {
    unsigned char value;
    value = 224 | (rate & 3);
    if (white) value = value | 4;
    coleco_out_sound(value);
}

void coleco_sound_off() {
    coleco_sound_volume(0, COLECO_SOUND_OFF);
    coleco_sound_volume(1, COLECO_SOUND_OFF);
    coleco_sound_volume(2, COLECO_SOUND_OFF);
    coleco_sound_volume(3, COLECO_SOUND_OFF);
}
