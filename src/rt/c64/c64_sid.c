#include "c64.h"

#define SID 0xD400u
#define SID_FC_LO 21
#define SID_FC_HI 22
#define SID_RES_FILT 23
#define SID_MODE_VOL 24
#define SID_POTX *(unsigned char *)0xD419u
#define SID_POTY *(unsigned char *)0xD41Au
#define SID_OSC3 *(unsigned char *)0xD41Bu
#define SID_ENV3 *(unsigned char *)0xD41Cu

// Each voice has seven registers: frequency low/high, pulse width low/high, control,
// attack/decay, sustain/release.
#define VOICE(v) ((v) * 7)

void c64_sid_write(unsigned char reg, unsigned char value) {
    *(unsigned char *)(SID + reg) = value;
}

void c64_sid_freq(unsigned char voice, unsigned int freq) {
    c64_sid_write(VOICE(voice), freq & 255);
    c64_sid_write(VOICE(voice) + 1, freq >> 8);
}

void c64_sid_pulse(unsigned char voice, unsigned int width) {
    c64_sid_write(VOICE(voice) + 2, width & 255);
    c64_sid_write(VOICE(voice) + 3, (width >> 8) & 15);
}

void c64_sid_control(unsigned char voice, unsigned char control) {
    c64_sid_write(VOICE(voice) + 4, control);
}

void c64_sid_adsr(unsigned char voice, unsigned char attack, unsigned char decay,
                  unsigned char sustain, unsigned char release) {
    c64_sid_write(VOICE(voice) + 5, ((attack & 15) << 4) | (decay & 15));
    c64_sid_write(VOICE(voice) + 6, ((sustain & 15) << 4) | (release & 15));
}

// The cutoff's low three bits go in $D415, the high eight in $D416.
void c64_sid_filter(unsigned int cutoff, unsigned char resonance, unsigned char route) {
    c64_sid_write(SID_FC_LO, cutoff & 7);
    c64_sid_write(SID_FC_HI, (cutoff >> 3) & 255);
    c64_sid_write(SID_RES_FILT, ((resonance & 15) << 4) | (route & 15));
}

void c64_sid_volume(unsigned char mode, unsigned char volume) {
    c64_sid_write(SID_MODE_VOL, (mode & 0xF0) | (volume & 15));
}

void c64_sid_reset() {
    unsigned char r;
    r = 0;
    while (r < 25) {
        c64_sid_write(r, 0);
        r = r + 1;
    }
}

unsigned char c64_sid_potx() {
    return SID_POTX;
}

unsigned char c64_sid_poty() {
    return SID_POTY;
}

unsigned char c64_sid_osc3() {
    return SID_OSC3;
}

unsigned char c64_sid_env3() {
    return SID_ENV3;
}
