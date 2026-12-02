#include "ti994a.h"

#define SOUND_PORT 33792u  // $8400

// Register writes: a latch byte 1 c c t d d d d selects channel cc and its tone (t = 0) or
// attenuation (t = 1) register and writes dddd; a tone period's upper six bits follow in a second
// byte 0 x d d d d d d.

void ti_sound_write(unsigned char value) { *(unsigned char *)SOUND_PORT = value; }

void ti_sound_tone(unsigned char channel, unsigned int period) {
    ti_sound_write(128 | ((channel & 3) << 5) | (period & 15));
    ti_sound_write((period >> 4) & 63);
}

// Rounds 3579545 / 32 = 111861 (more than 16 bits) divided by hz as 2 * (55930 / hz) plus the
// rounded share of 2 * (55930 % hz) + 1, counted without overflowing 16 bits.
unsigned int ti_sound_period(unsigned int hz) {
    unsigned int q;
    unsigned int r;
    if (hz < 110) return 1023;
    q = (55930u / hz) * 2;
    r = 55930u % hz;
    if (r >= hz - r) {
        q = q + 1;
        r = r - (hz - r);
    } else {
        r = r + r;
    }
    if (r >= hz - 1 - hz / 2) q = q + 1;
    if (q > 1023) return 1023;
    if (q == 0) return 1;
    return q;
}

void ti_sound_volume(unsigned char channel, unsigned char attenuation) {
    ti_sound_write(144 | ((channel & 3) << 5) | (attenuation & 15));
}

void ti_sound_noise(unsigned char white, unsigned char rate) {
    unsigned char value;
    value = 224 | (rate & 3);
    if (white) value = value | 4;
    ti_sound_write(value);
}

void ti_sound_off() {
    ti_sound_volume(0, TI_SOUND_OFF);
    ti_sound_volume(1, TI_SOUND_OFF);
    ti_sound_volume(2, TI_SOUND_OFF);
    ti_sound_volume(3, TI_SOUND_OFF);
}
