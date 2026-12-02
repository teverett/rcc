#include "c64.h"

void c64_listen(unsigned char device) {
    c64_kernal(C64_LISTEN, device, 0, 0, 0);
}

void c64_second(unsigned char secondary) {
    c64_kernal(C64_SECOND, secondary, 0, 0, 0);
}

void c64_ciout(unsigned char c) {
    c64_kernal(C64_CIOUT, c, 0, 0, 0);
}

void c64_unlsn() {
    c64_kernal(C64_UNLSN, 0, 0, 0, 0);
}

void c64_talk(unsigned char device) {
    c64_kernal(C64_TALK, device, 0, 0, 0);
}

void c64_tksa(unsigned char secondary) {
    c64_kernal(C64_TKSA, secondary, 0, 0, 0);
}

unsigned char c64_acptr() {
    return c64_kernal(C64_ACPTR, 0, 0, 0, 0);
}

void c64_untlk() {
    c64_kernal(C64_UNTLK, 0, 0, 0, 0);
}
