#include "dragon64.h"

// BASIC's cassette parameters: block type, block length and buffer address.
#define DRAGON64_CAS_TYPE 124u
#define DRAGON64_CAS_LEN 125u
#define DRAGON64_CAS_BUF 126u
#define DRAGON64_TIMER 274u
#define DRAGON64_JUMP_TABLE_32K 40960u
#define DRAGON64_JUMP_TABLE_64K 57344u

// The CC register found by the last dragon64_cas_*_start(), the ROM's BLKIN result, whether
// that start found BASIC in 64K mode, and the routine address the next call jumps to.
unsigned char dragon64_cas_cc;
unsigned char dragon64_cas_result;
int dragon64_cas_64k;
unsigned dragon64_cas_vec;
// dragon64_basic_64k()'s saved CC and result.
unsigned char dragon64_probe_cc;
unsigned char dragon64_probe_result;

int dragon64_printer_busy() {
    unsigned char *pb;
    pb = (unsigned char *)DRAGON64_PIA1_DB;
    return *pb & 1;
}

void dragon64_printer_putc(unsigned char c) {
    unsigned char *data;
    unsigned char *strobe;
    data = (unsigned char *)DRAGON64_PIA0_DB;
    strobe = (unsigned char *)DRAGON64_PIA1_DA;
    while (dragon64_printer_busy()) {
    }
    *data = c;
    *strobe = *strobe | 2;
    *strobe = *strobe & 253;
    *data = 255;
}

void dragon64_printer_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dragon64_printer_putc(s[i]);
        i = i + 1;
    }
}

void dragon64_motor_on() {
    unsigned char *cra;
    cra = (unsigned char *)DRAGON64_PIA1_CRA;
    *cra = *cra | 56;
}

void dragon64_motor_off() {
    unsigned char *cra;
    cra = (unsigned char *)DRAGON64_PIA1_CRA;
    *cra = (*cra | 48) & 247;
}

int dragon64_basic_64k() {
    asm {
        tfr cc,a
        sta [g_dragon64_probe_cc]
        orcc 0x50
        lda [0xA000]
        coma
        sta [0xA000]
        cmpa [0xA000]
        lbne d64_probe_rom
        coma
        sta [0xA000]
        lda 1
        lbra d64_probe_done
d64_probe_rom:
        clra
d64_probe_done:
        sta [g_dragon64_probe_result]
        lda [g_dragon64_probe_cc]
        tfr a,cc
    }
    return dragon64_probe_result;
}

// Loads dragon64_cas_vec with indirect jump table entry `offset` (4 CSRDON, 6 BLKIN, 8 BLKOUT,
// 12 WRTLDR) of the BASIC that is running.
void dragon64_cas_entry(unsigned offset) {
    unsigned *table;
    table = (unsigned *)DRAGON64_JUMP_TABLE_32K;
    if (dragon64_cas_64k) table = (unsigned *)DRAGON64_JUMP_TABLE_64K;
    dragon64_cas_vec = table[offset >> 1];
}

void dragon64_cas_write_start() {
    dragon64_cas_64k = dragon64_basic_64k();
    dragon64_cas_entry(12);
    asm {
        pshs u,y,x
        tfr cc,a
        sta [g_dragon64_cas_cc]
        ldx [g_dragon64_cas_vec]
        jsr 0,x
        puls x,y,u
    }
}

void dragon64_cas_write_block(int type, unsigned char *buf, int len) {
    unsigned char *p;
    unsigned *bufp;
    p = (unsigned char *)DRAGON64_CAS_TYPE;
    p[0] = type;
    p[1] = len;
    bufp = (unsigned *)DRAGON64_CAS_BUF;
    *bufp = (unsigned)buf;
    dragon64_cas_entry(8);
    asm {
        pshs u,y,x
        ldx [g_dragon64_cas_vec]
        jsr 0,x
        puls x,y,u
    }
}

void dragon64_cas_read_start() {
    dragon64_cas_64k = dragon64_basic_64k();
    dragon64_cas_entry(4);
    asm {
        pshs u,y,x
        tfr cc,a
        sta [g_dragon64_cas_cc]
        ldx [g_dragon64_cas_vec]
        jsr 0,x
        puls x,y,u
    }
}

int dragon64_cas_read_block(unsigned char *buf) {
    unsigned *bufp;
    bufp = (unsigned *)DRAGON64_CAS_BUF;
    *bufp = (unsigned)buf;
    dragon64_cas_entry(6);
    asm {
        pshs u,y,x
        ldx [g_dragon64_cas_vec]
        jsr 0,x
        sta [g_dragon64_cas_result]
        puls x,y,u
    }
    return dragon64_cas_result;
}

int dragon64_cas_block_type() {
    unsigned char *p;
    p = (unsigned char *)DRAGON64_CAS_TYPE;
    return *p;
}

int dragon64_cas_block_length() {
    unsigned char *p;
    p = (unsigned char *)DRAGON64_CAS_LEN;
    return *p;
}

void dragon64_cas_stop() {
    dragon64_motor_off();
    asm {
        lda [g_dragon64_cas_cc]
        tfr a,cc
    }
}

unsigned dragon64_timer() {
    unsigned *t;
    t = (unsigned *)DRAGON64_TIMER;
    return *t;
}

void dragon64_set_timer(unsigned value) {
    unsigned *t;
    t = (unsigned *)DRAGON64_TIMER;
    *t = value;
}
