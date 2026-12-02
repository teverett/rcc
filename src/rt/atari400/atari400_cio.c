#include "atari400.h"

unsigned char cio_a;
unsigned char cio_x;
unsigned char cio_y;
unsigned char atari_stat;
unsigned char atari_kopen;

// The IOCB cio_select() chose ($0340 + 16 * iocb).
unsigned char *cio_p;

// A device/file spec copied from a C string with an EOL appended, since
// DOS ends a filename at the EOL.
unsigned char cio_spec[64];

void cio_select(unsigned char iocb) {
    unsigned int a;
    cio_x = (iocb & 7) * 16;
    a = 832 + cio_x;
    cio_p = (unsigned char *)a;
    cio_a = 0;
}

// Stores `cmd` in the selected IOCB's ICCOM and calls CIOV with X = cio_x
// and A = cio_a.
unsigned char cio_call(unsigned char cmd) {
    cio_p[2] = cmd;
    asm {
        ldx g_cio_x
        lda g_cio_a
        jsr 58454  ; CIOV, $E456
        sta g_cio_a
        sty g_cio_y
    }
    atari_stat = cio_y;
    return cio_y;
}

// ICBAL/ICBAH = addr, ICBLL/ICBLH = len.
void cio_buffer(int addr, int len) {
    cio_p[4] = addr & 255;
    cio_p[5] = (addr >> 8) & 255;
    cio_p[8] = len & 255;
    cio_p[9] = (len >> 8) & 255;
}

unsigned char cio_transfer(unsigned char iocb, unsigned char cmd, unsigned char *buf, int len) {
    cio_select(iocb);
    cio_buffer(atari_addr(buf), len);
    return cio_call(cmd);
}

unsigned char atari_last_status() {
    return atari_stat;
}

unsigned char atari_cio(unsigned char iocb, unsigned char cmd, unsigned char a) {
    cio_select(iocb);
    cio_a = a;
    return cio_call(cmd);
}

int atari_cio_count(unsigned char iocb) {
    cio_select(iocb);
    return cio_p[8] + cio_p[9] * 256;
}

unsigned char atari_xio(unsigned char cmd, unsigned char iocb, unsigned char aux1, unsigned char aux2, char *spec) {
    int n;
    n = 0;
    while (spec[n] != 0 && n < 63) {
        cio_spec[n] = spec[n];
        n = n + 1;
    }
    cio_spec[n] = ATARI_EOL;
    cio_select(iocb);
    cio_buffer(atari_addr(&cio_spec[0]), n + 1);
    cio_p[10] = aux1;
    cio_p[11] = aux2;
    return cio_call(cmd);
}

unsigned char atari_open(unsigned char iocb, char *spec, unsigned char aux1, unsigned char aux2) {
    return atari_xio(3, iocb, aux1, aux2, spec);
}

unsigned char atari_close(unsigned char iocb) {
    return atari_cio(iocb, 12, 0);
}

unsigned char atari_get_record(unsigned char iocb, unsigned char *buf, int len) {
    return cio_transfer(iocb, 5, buf, len);
}

unsigned char atari_get_chars(unsigned char iocb, unsigned char *buf, int len) {
    return cio_transfer(iocb, 7, buf, len);
}

unsigned char atari_put_record(unsigned char iocb, unsigned char *buf, int len) {
    return cio_transfer(iocb, 9, buf, len);
}

unsigned char atari_put_chars(unsigned char iocb, unsigned char *buf, int len) {
    return cio_transfer(iocb, 11, buf, len);
}

int atari_get_byte(unsigned char iocb) {
    cio_select(iocb);
    cio_p[8] = 0;
    cio_p[9] = 0;
    if (cio_call(7) >= 128) return -1;
    return cio_a;
}

unsigned char atari_put_byte(unsigned char iocb, unsigned char c) {
    cio_select(iocb);
    cio_p[8] = 0;
    cio_p[9] = 0;
    cio_a = c;
    return cio_call(11);
}

unsigned char atari_status(unsigned char iocb) {
    return atari_cio(iocb, 13, 0);
}

unsigned char atari_rename(unsigned char iocb, char *spec) {
    return atari_xio(32, iocb, 0, 0, spec);
}

unsigned char atari_delete(unsigned char iocb, char *spec) {
    return atari_xio(33, iocb, 0, 0, spec);
}

unsigned char atari_lock(unsigned char iocb, char *spec) {
    return atari_xio(35, iocb, 0, 0, spec);
}

unsigned char atari_unlock(unsigned char iocb, char *spec) {
    return atari_xio(36, iocb, 0, 0, spec);
}

unsigned char atari_format(unsigned char iocb, char *spec) {
    return atari_xio(254, iocb, 0, 0, spec);
}

unsigned char atari_note(unsigned char iocb) {
    return atari_cio(iocb, 38, 0);
}

int atari_note_sector(unsigned char iocb) {
    cio_select(iocb);
    return cio_p[12] + cio_p[13] * 256;
}

unsigned char atari_note_byte(unsigned char iocb) {
    cio_select(iocb);
    return cio_p[14];
}

unsigned char atari_point(unsigned char iocb, int sector, unsigned char byte) {
    cio_select(iocb);
    cio_p[12] = sector & 255;
    cio_p[13] = (sector >> 8) & 255;
    cio_p[14] = byte;
    return cio_call(37);
}

// --- Line input and keyboard ------------------------------------------------

int atari_getline(unsigned char *buf, int len) {
    int n;
    if (len < 1) return 0;
    n = 0;
    if (atari_get_record(0, buf, len - 1) < 128 || atari_stat == ATARI_TRUNCATED) {
        n = cio_p[8] + cio_p[9] * 256;
    }
    if (n > 0 && buf[n - 1] == ATARI_EOL) n = n - 1;
    buf[n] = 0;
    return n;
}

unsigned char atari_getkey() {
    if (!atari_kopen) {
        atari_close(7);
        if (atari_open(7, "K:", ATARI_READ, 0) >= 128) return 0;
        atari_kopen = 1;
    }
    atari_get_byte(7);
    return cio_a;
}
