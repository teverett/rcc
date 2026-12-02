#include "vic20.h"

unsigned char iec_a;

void v20_listen(unsigned char device) {
    iec_a = device;
    asm {
        lda g_iec_a
        jsr 0xFFB1  ; LISTEN
    }
}

void v20_second(unsigned char secondary) {
    iec_a = secondary;
    asm {
        lda g_iec_a
        jsr 0xFF93  ; SECOND
    }
}

void v20_ciout(unsigned char c) {
    iec_a = c;
    asm {
        lda g_iec_a
        jsr 0xFFA8  ; CIOUT
    }
}

void v20_unlsn() {
    asm {
        jsr 0xFFAE  ; UNLSN
    }
}

void v20_talk(unsigned char device) {
    iec_a = device;
    asm {
        lda g_iec_a
        jsr 0xFFB4  ; TALK
    }
}

void v20_tksa(unsigned char secondary) {
    iec_a = secondary;
    asm {
        lda g_iec_a
        jsr 0xFF96  ; TKSA
    }
}

unsigned char v20_acptr() {
    asm {
        jsr 0xFFA5  ; ACPTR
        sta g_iec_a
    }
    return iec_a;
}

void v20_untlk() {
    asm {
        jsr 0xFFAB  ; UNTLK
    }
}
