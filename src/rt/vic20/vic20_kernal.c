#include "vic20.h"

unsigned char k_a;
unsigned char k_x;
unsigned char k_y;
unsigned char k_carry;
// A `JMP addr` instruction built in RAM for v20_kernal() to call: unlike `JMP (vector)`, it has
// no page-boundary wrap when the cell lands at $xxFF.
unsigned char k_jmp[3];

unsigned char v20_kernal(unsigned int addr, unsigned char a, unsigned char x, unsigned char y,
                         unsigned char carry) {
    k_jmp[0] = 0x4C;
    k_jmp[1] = addr & 255;
    k_jmp[2] = addr >> 8;
    k_a = a;
    k_x = x;
    k_y = y;
    k_carry = carry;
    // lda/ldx/ldy and sta/stx/sty leave the carry flag alone.
    asm {
        lda g_k_carry
        beq v20_k_clear
        sec
        jmp v20_k_load
v20_k_clear:
        clc
v20_k_load:
        lda g_k_a
        ldx g_k_x
        ldy g_k_y
        jsr g_k_jmp
        sta g_k_a
        stx g_k_x
        sty g_k_y
        bcs v20_k_set
        ldai 0
        jmp v20_k_store
v20_k_set:
        ldai 1
v20_k_store:
        sta g_k_carry
    }
    return k_a;
}

unsigned char v20_kernal_x() {
    return k_x;
}

unsigned char v20_kernal_y() {
    return k_y;
}

unsigned char v20_kernal_carry() {
    return k_carry;
}
