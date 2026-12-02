#include "coco.h"

void coco_sound_on() {
    unsigned char *cra;
    unsigned char *crb;
    unsigned char *snd;
    cra = (unsigned char *)COCO_PIA0_CRA;
    crb = (unsigned char *)COCO_PIA0_CRB;
    snd = (unsigned char *)COCO_PIA1_CRB;
    *cra = (*cra | 48) & 247;
    *crb = (*crb | 48) & 247;
    *snd = *snd | 56;
}

void coco_sound_off() {
    unsigned char *snd;
    snd = (unsigned char *)COCO_PIA1_CRB;
    *snd = (*snd | 48) & 247;
}

void coco_dac(int level) {
    unsigned char *dac;
    dac = (unsigned char *)COCO_PIA1_DA;
    *dac = ((level & 63) << 2) | 2;
}

void coco_tone(int half_period, int cycles, int volume) {
    int n;
    int d;
    coco_sound_on();
    n = 0;
    while (n < cycles) {
        coco_dac(volume);
        d = 0;
        while (d < half_period) d = d + 1;
        coco_dac(0);
        d = 0;
        while (d < half_period) d = d + 1;
        n = n + 1;
    }
}
