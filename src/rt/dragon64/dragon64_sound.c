#include "dragon64.h"

void dragon64_sound_on() {
    unsigned char *cra;
    unsigned char *crb;
    unsigned char *snd;
    cra = (unsigned char *)DRAGON64_PIA0_CRA;
    crb = (unsigned char *)DRAGON64_PIA0_CRB;
    snd = (unsigned char *)DRAGON64_PIA1_CRB;
    *cra = (*cra | 48) & 247;
    *crb = (*crb | 48) & 247;
    *snd = *snd | 56;
}

void dragon64_sound_off() {
    unsigned char *snd;
    snd = (unsigned char *)DRAGON64_PIA1_CRB;
    *snd = (*snd | 48) & 247;
}

void dragon64_dac(int level) {
    unsigned char *dac;
    dac = (unsigned char *)DRAGON64_PIA1_DA;
    *dac = ((level & 63) << 2) | (*dac & 2);
}

void dragon64_tone(int half_period, int cycles, int volume) {
    int n;
    int d;
    dragon64_sound_on();
    n = 0;
    while (n < cycles) {
        dragon64_dac(volume);
        d = 0;
        while (d < half_period) d = d + 1;
        dragon64_dac(0);
        d = 0;
        while (d < half_period) d = d + 1;
        n = n + 1;
    }
}
