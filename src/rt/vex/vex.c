#include "vex.h"

// Every asm{} block here talks to the C level through this one global cell, the same convention
// src/rt/c64/c64.c's own `rt_a` uses: a plain C assignment sets it up, the block itself names it
// directly (`G_vex_rt_a`, this backend's own Global label prefix - see VexCodegen.h). Deliberately
// not `static`: a `static` global's label is mangled per translation unit (see IR.h's own
// comment), which this hand-written asm text can't follow.
int vex_rt_a;

void vex_putc(unsigned char c) {
    vex_rt_a = c;
    asm {
        ldi r0, G_vex_rt_a
        ld r0, r0
        ldi r1, 0x18
        deo r1, r0
    }
}

void vex_eputc(unsigned char c) {
    vex_rt_a = c;
    asm {
        ldi r0, G_vex_rt_a
        ld r0, r0
        ldi r1, 0x19
        deo r1, r0
    }
}

void vex_puts(char *s) {
    while (*s) {
        vex_putc(*s);
        s = s + 1;
    }
}

void vex_eputs(char *s) {
    while (*s) {
        vex_eputc(*s);
        s = s + 1;
    }
}

unsigned char vex_getc() {
    asm {
        ldi r0, 0x10
        dei r1, r0
        ldi r0, G_vex_rt_a
        st r0, r1
    }
    return vex_rt_a;
}

unsigned char vex_eof() {
    asm {
        ldi r0, 0x11
        dei r1, r0
        ldi r0, G_vex_rt_a
        st r0, r1
    }
    return vex_rt_a;
}

void vex_exit(int code) {
    vex_rt_a = code;
    asm {
        ldi r0, G_vex_rt_a
        ld r0, r0
        ldi r1, 0
        deo r1, r0
    }
}

int vex_rt_b;

unsigned char vex_in(unsigned char port) {
    vex_rt_a = port;
    asm {
        ldi r0, G_vex_rt_a
        ld r0, r0
        dei r1, r0
        ldi r0, G_vex_rt_a
        st r0, r1
    }
    return vex_rt_a;
}

void vex_out(unsigned char port, unsigned char value) {
    vex_rt_a = port;
    vex_rt_b = value;
    asm {
        ldi r0, G_vex_rt_a
        ld r0, r0
        ldi r1, G_vex_rt_b
        ld r1, r1
        deo r0, r1
    }
}

void vex_sei() {
    asm {
        sei
    }
}

void vex_cli() {
    asm {
        cli
    }
}

void vex_hlt() {
    asm {
        hlt
    }
}

// Trampoline layout (42 bytes, padded to 44): PSH R0..R7, LDI R0 <handler>, CAL R0,
// POP R7..R0, SEI, IRET. SEI sits immediately before IRET because its effect is delayed by one
// instruction, so no interrupt can be taken between them. Memory below 0x0100 is free RAM, and
// ST writes a whole big-endian word, so the bytes are packed four to a word.
void vex_install_trampoline(unsigned int at, unsigned int handler) {
    unsigned char b[44];
    unsigned int *p;
    int i;
    int r;

    i = 0;
    r = 0;
    while (r < 8) {
        b[i] = 0x14;
        b[i + 1] = r;
        i = i + 2;
        r = r + 1;
    }
    b[i] = 0x01;
    b[i + 1] = 0;
    b[i + 2] = (handler / 0x1000000) & 0xFF;
    b[i + 3] = (handler / 0x10000) & 0xFF;
    b[i + 4] = (handler / 0x100) & 0xFF;
    b[i + 5] = handler & 0xFF;
    b[i + 6] = 0x09;
    b[i + 7] = 0;
    i = i + 8;
    r = 7;
    while (r >= 0) {
        b[i] = 0x15;
        b[i + 1] = r;
        i = i + 2;
        r = r - 1;
    }
    b[i] = 0x17;
    b[i + 1] = 0x16;
    b[i + 2] = 0;
    b[i + 3] = 0;

    i = 0;
    while (i < 44) {
        p = (unsigned int *)(at + i);
        *p = b[i] * 0x1000000 + b[i + 1] * 0x10000 + b[i + 2] * 0x100 + b[i + 3];
        i = i + 4;
    }
}

void vex_set_irq_handler(int handler) {
    unsigned int *vector;
    vex_install_trampoline(VEX_IRQ_TRAMPOLINE, handler);
    vector = (unsigned int *)VEX_IRQ_VECTOR;
    *vector = VEX_IRQ_TRAMPOLINE;
}

void vex_set_nmi_handler(int handler) {
    unsigned int *vector;
    vex_install_trampoline(VEX_NMI_TRAMPOLINE, handler);
    vector = (unsigned int *)VEX_NMI_VECTOR;
    *vector = VEX_NMI_TRAMPOLINE;
}
