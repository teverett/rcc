#include "atari400.h"

unsigned char hw_y;

void atari_sound(unsigned char voice, unsigned char pitch, unsigned char distortion, unsigned char volume) {
    unsigned char *pokey;
    unsigned int a;
    a = 53760;  // AUDF1, $D200
    pokey = (unsigned char *)a;
    pokey[8] = 0;   // AUDCTL
    pokey[15] = 3;  // SKCTL
    a = (voice & 3) * 2;
    pokey[a] = pitch;
    pokey[a + 1] = (distortion & 15) * 16 + (volume & 15);
}

void atari_sound_off() {
    asm {
        ldai 0
        sta 53761  ; AUDC1, $D201
        sta 53763  ; AUDC2
        sta 53765  ; AUDC3
        sta 53767  ; AUDC4
    }
}

void atari_audctl(unsigned char v) {
    atari_poke(53768, v);
}

unsigned char atari_stick(unsigned char n) {
    return atari_peek(632 + (n & 3));  // STICK0, $0278
}

unsigned char atari_strig(unsigned char n) {
    return atari_peek(644 + (n & 3));  // STRIG0, $0284
}

unsigned char atari_paddle(unsigned char n) {
    return atari_peek(624 + (n & 7));  // PADDL0, $0270
}

unsigned char atari_ptrig(unsigned char n) {
    return atari_peek(636 + (n & 7));  // PTRIG0, $027C
}

unsigned char atari_consol() {
    return atari_peek(53279) & 7;  // CONSOL, $D01F
}

unsigned char atari_jiffy() {
    return atari_peek(20);  // RTCLOK+2, $14
}

void atari_delay(unsigned char n) {
    unsigned char last;
    while (n != 0) {
        last = atari_jiffy();
        while (atari_jiffy() == last) {
        }
        n = n - 1;
    }
}

unsigned char atari_sio(unsigned char device, unsigned char unit, unsigned char cmd, unsigned char dir,
                        unsigned char *buf, int len, int aux) {
    unsigned char *dcb;
    int a;
    unsigned int d;
    a = atari_addr(buf);
    d = 768;  // DDEVIC, $0300
    dcb = (unsigned char *)d;
    dcb[0] = device;
    dcb[1] = unit;              // DUNIT
    dcb[2] = cmd;               // DCOMND
    dcb[3] = dir;               // DSTATS
    dcb[4] = a & 255;           // DBUFLO
    dcb[5] = (a >> 8) & 255;
    dcb[6] = 31;                // DTIMLO, timeout in seconds
    dcb[8] = len & 255;         // DBYTLO
    dcb[9] = (len >> 8) & 255;
    dcb[10] = aux & 255;        // DAUX1
    dcb[11] = (aux >> 8) & 255;
    asm {
        jsr 58457  ; SIOV, $E459
        sty g_hw_y
    }
    return hw_y;
}

unsigned char atari_read_sector(unsigned char drive, int sector, unsigned char *buf) {
    return atari_sio(49, drive, 82, 64, buf, 128, sector);  // $31, 'R'
}

unsigned char atari_write_sector(unsigned char drive, int sector, unsigned char *buf) {
    return atari_sio(49, drive, 87, 128, buf, 128, sector);  // 'W'
}

unsigned char atari_drive_status(unsigned char drive, unsigned char *buf) {
    return atari_sio(49, drive, 83, 64, buf, 4, 0);  // 'S'
}
