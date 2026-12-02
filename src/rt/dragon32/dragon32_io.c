#include "dragon32.h"

// BASIC's cassette parameters: block type, block length and buffer address.
#define DRAGON32_CAS_TYPE 124u
#define DRAGON32_CAS_LEN 125u
#define DRAGON32_CAS_BUF 126u
#define DRAGON32_TIMER 274u

// The CC register found by the last dragon32_cas_*_start(), and the ROM's RDBLK result.
unsigned char dragon32_cas_cc;
unsigned char dragon32_cas_result;

int dragon32_printer_busy() {
    unsigned char *pb;
    pb = (unsigned char *)DRAGON32_PIA1_DB;
    return *pb & 1;
}

void dragon32_printer_putc(unsigned char c) {
    unsigned char *data;
    unsigned char *strobe;
    data = (unsigned char *)DRAGON32_PIA0_DB;
    strobe = (unsigned char *)DRAGON32_PIA1_DA;
    while (dragon32_printer_busy()) {
    }
    *data = c;
    *strobe = *strobe | 2;
    *strobe = *strobe & 253;
    *data = 255;
}

void dragon32_printer_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dragon32_printer_putc(s[i]);
        i = i + 1;
    }
}

void dragon32_motor_on() {
    unsigned char *cra;
    cra = (unsigned char *)DRAGON32_PIA1_CRA;
    *cra = *cra | 56;
}

void dragon32_motor_off() {
    unsigned char *cra;
    cra = (unsigned char *)DRAGON32_PIA1_CRA;
    *cra = (*cra | 48) & 247;
}

void dragon32_cas_write_start() {
    asm {
        pshs u,y,x
        tfr cc,a
        sta [g_dragon32_cas_cc]
        ldx [0xA00C]
        jsr 0,x
        puls x,y,u
    }
}

void dragon32_cas_write_block(int type, unsigned char *buf, int len) {
    unsigned char *p;
    unsigned *bufp;
    p = (unsigned char *)DRAGON32_CAS_TYPE;
    p[0] = type;
    p[1] = len;
    bufp = (unsigned *)DRAGON32_CAS_BUF;
    *bufp = (unsigned)buf;
    asm {
        pshs u,y,x
        ldx [0xA008]
        jsr 0,x
        puls x,y,u
    }
}

void dragon32_cas_read_start() {
    asm {
        pshs u,y,x
        tfr cc,a
        sta [g_dragon32_cas_cc]
        ldx [0xA004]
        jsr 0,x
        puls x,y,u
    }
}

int dragon32_cas_read_block(unsigned char *buf) {
    unsigned *bufp;
    bufp = (unsigned *)DRAGON32_CAS_BUF;
    *bufp = (unsigned)buf;
    asm {
        pshs u,y,x
        ldx [0xA006]
        jsr 0,x
        sta [g_dragon32_cas_result]
        puls x,y,u
    }
    return dragon32_cas_result;
}

int dragon32_cas_block_type() {
    unsigned char *p;
    p = (unsigned char *)DRAGON32_CAS_TYPE;
    return *p;
}

int dragon32_cas_block_length() {
    unsigned char *p;
    p = (unsigned char *)DRAGON32_CAS_LEN;
    return *p;
}

void dragon32_cas_stop() {
    dragon32_motor_off();
    asm {
        lda [g_dragon32_cas_cc]
        tfr a,cc
    }
}

unsigned dragon32_timer() {
    unsigned *t;
    t = (unsigned *)DRAGON32_TIMER;
    return *t;
}

void dragon32_set_timer(unsigned value) {
    unsigned *t;
    t = (unsigned *)DRAGON32_TIMER;
    *t = value;
}
