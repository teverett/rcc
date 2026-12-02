#include "cpc.h"

// Staging cells for the asm blocks, which can only reach globals.
unsigned char rt_a;
unsigned char rt_port;

void rt_cpc_out(unsigned char port, unsigned char value) {
    rt_port = port;
    rt_a = value;
    asm {
        di
        ld a, [g_rt_port]
        ld b, a
        ld a, [g_rt_a]
        out [c], a
    }
}

void cpc_set_pen(unsigned char pen, unsigned char color) {
    if (pen >= 16) {
        rt_cpc_out(127, 16);
    } else {
        rt_cpc_out(127, pen);
    }
    rt_cpc_out(127, 64 | (color & 31));
}

void cpc_set_mode(unsigned char mode) {
    rt_cpc_out(127, 140 | (mode & 3));  // bits 2/3 set: lower/upper ROM paged out
}

void cpc_cls() {
    unsigned char *screen;
    unsigned int i;
    screen = (unsigned char *)CPC_SCREEN_BASE;
    i = 0;
    while (i < CPC_SCREEN_SAFE_BYTES) {
        screen[i] = 0;
        i = i + 1;
    }
}

unsigned int rt_cpc_line(unsigned char y) {
    unsigned int addr;
    unsigned int line;
    unsigned int row;
    row = y >> 3;
    line = y & 7;
    addr = 49152u;
    addr = addr + row * 80;
    addr = addr + (line << 11);
    return addr;
}

void rt_cpc_merge(unsigned int addr, unsigned char mask, unsigned char bits) {
    unsigned char *byte;
    byte = (unsigned char *)addr;
    *byte = (*byte & (~mask)) | (bits & mask);
}

void cpc_set_pixel(unsigned int x, unsigned char y, unsigned char on) {
    unsigned char mask;
    if (y >= CPC_SCREEN_SAFE_LINES) return;
    if (x >= 640) return;
    mask = 128 >> (x & 7);
    if (on) {
        rt_cpc_merge(rt_cpc_line(y) + (x >> 3), mask, 255);
    } else {
        rt_cpc_merge(rt_cpc_line(y) + (x >> 3), mask, 0);
    }
}

void cpc_set_pixel_mode1(unsigned int x, unsigned char y, unsigned char pen) {
    unsigned char bits;
    unsigned char shift;
    if (y >= CPC_SCREEN_SAFE_LINES) return;
    if (x >= 320) return;
    bits = ((pen & 1) << 7) | ((pen & 2) << 2);
    shift = x & 3;
    rt_cpc_merge(rt_cpc_line(y) + (x >> 2), 136 >> shift, bits >> shift);
}

void cpc_set_pixel_mode0(unsigned char x, unsigned char y, unsigned char pen) {
    unsigned char bits;
    unsigned char shift;
    if (y >= CPC_SCREEN_SAFE_LINES) return;
    if (x >= 160) return;
    bits = ((pen & 1) << 7) | ((pen & 2) << 2) | ((pen & 4) << 3) | ((pen & 8) >> 2);
    shift = x & 1;
    rt_cpc_merge(rt_cpc_line(y) + (x >> 1), 170 >> shift, bits >> shift);
}

// Same bus sequence as the firmware's own keyboard scan: latch PSG register 14 (its I/O port A),
// switch PPI port A to input, put the line number and BC1 (PSG read) on port C, read port A,
// then restore port A to output and the PSG to inactive. A 0 bit in the raw value is a held key.
unsigned char cpc_key_row(unsigned char line) {
    if (line > 9) return 0;
    rt_a = 64 | line;
    asm {
        di
        ld bc, 62478  ; $F40E - PPI port A: PSG register 14
        out [c], c
        ld bc, 63168  ; $F6C0 - PPI port C: BDIR=1 BC1=1, latch register number
        out [c], c
        ld bc, 62976  ; $F600 - PSG inactive
        out [c], c
        ld bc, 63378  ; $F792 - PPI control: port A input, port B input, port C output
        out [c], c
        ld a, [g_rt_a]
        ld b, 246     ; $F6 - PPI port C: BC1=1 (PSG read), keyboard line in bits 0-3
        out [c], a
        ld b, 244     ; $F4 - PPI port A
        in a, [c]
        ld [g_rt_a], a
        ld bc, 63362  ; $F782 - PPI control: port A output again
        out [c], c
        ld bc, 62976  ; $F600 - PSG inactive
        out [c], c
    }
    return ~rt_a;
}

unsigned char cpc_key_pressed(unsigned char key) {
    if (key >= 80) return 0;
    return (cpc_key_row(key >> 3) >> (key & 7)) & 1;
}

// The register-select and write strobes (BDIR high) must each last under 10us, so the whole
// sequence runs as consecutive OUTs, as the firmware's MC SOUND REGISTER does.
void cpc_psg_write(unsigned char reg, unsigned char value) {
    if (reg == 7) value = value & 63;
    rt_port = reg;
    rt_a = value;
    asm {
        di
        ld a, [g_rt_port]
        ld b, 244     ; $F4 - PPI port A: register number
        out [c], a
        ld bc, 63168  ; $F6C0 - BDIR=1 BC1=1: latch register number
        out [c], c
        ld bc, 62976  ; $F600 - inactive
        out [c], c
        ld a, [g_rt_a]
        ld b, 244     ; $F4 - PPI port A: data byte
        out [c], a
        ld bc, 63104  ; $F680 - BDIR=1 BC1=0: write register
        out [c], c
        ld bc, 62976  ; $F600 - inactive
        out [c], c
    }
}

unsigned int cpc_psg_tone_period(unsigned int hz) {
    unsigned int period;
    if (hz == 0) return 4095;
    period = 62500u / hz;
    if (period > 4095) return 4095;
    if (period == 0) return 1;
    return period;
}

void cpc_psg_tone(unsigned char channel, unsigned int period) {
    if (channel > 2) return;
    cpc_psg_write(channel << 1, period & 255);
    cpc_psg_write((channel << 1) + 1, (period >> 8) & 15);
}

void cpc_psg_volume(unsigned char channel, unsigned char volume) {
    if (channel > 2) return;
    cpc_psg_write(8 + channel, volume & 15);
}

void cpc_psg_noise(unsigned char period) {
    cpc_psg_write(6, period & 31);
}

void cpc_psg_mixer(unsigned char tone, unsigned char noise) {
    cpc_psg_write(7, ((~tone) & 7) | (((~noise) & 7) << 3));
}
