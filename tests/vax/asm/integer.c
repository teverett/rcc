// Integer arithmetic and logical instructions on byte, word, longword and quadword operands:
// 2- and 3-operand ADD/SUB/MUL/DIV/BIS/BIC/XOR, the ADWC/SBWC carry chains, ADAWI (its operand
// must be word aligned, so it uses the stack), EMUL/EDIV, ASHL/ASHQ/ROTL, INC/DEC, MNEG/MCOM,
// BIT/CMP/TST (read back through MOVPSL's condition codes), CLR, the CVT/MOVZ conversions,
// MOVQ/MOVO/CLRQ/CLRO and PUSHL. Every result is stored to `out` and compared with `want` in C.
// EXPECT_BYTES: 7a 51 52 00 54
// EXPECT_BYTES: 7b 51 52 56 57
// EXPECT_BYTES: 79 8f f0 52 54
// EXPECT_BYTES: 9c 08 51 52
// EXPECT_BYTES: d8 00 53
// EXPECT_BYTES: fd 7c ef
// EXPECT_BYTES: d9 00 53
// EXPECT_REG: r0 00000000
int out[50];
int want[50] = {
    -3, 0x123, 1000, 200, 0x0FFF002C, -6419754,
    0x7FFE, -42, 0x5A, 0x10203040,
    -2, 1, 2, 0,
    0x0003, 3,
    1000000, -3, -2, 0,
    0x12345678, 0x10000, 2, -4, 0x34567812,
    -100, -7, 0x0000FFF0, 0xFF, 1234, 0x10,
    0x7F, -32768, 0xFFFF, 0x80,
    4, 9,
    0x11, 0x22, 0x33, 0x44, 0, 0,
    0x77, 42, 8, 4, 4,
    -1, 4
};
unsigned char b[4];
short w[4];
int q[4];
int o[8];
int main() {
    int i;
#if defined(__VAX__)
    asm {
        ; 0-5: longword two- and three-operand arithmetic
        movl #5,r1
        subl3 #8,r1,g_out
        movl #0x100,r2
        bisl3 #0x23,r2,r3
        bicl2 #0x200,r3
        movl r3,g_out+4
        movl #10,r1
        mull3 #100,r1,g_out+8
        movl #2000,r1
        divl2 #10,r1
        movl r1,g_out+12
        movl #0x0FFF0000,r1
        addl2 #0x2C,r1
        movl r1,g_out+16
        subl3 #7654321,#1234567,g_out+20
        ; 6-9: word and byte forms
        movw #0x7FFF,r1
        decw r1
        cvtwl r1,g_out+24
        movb #-6,r1
        mulb2 #7,r1
        cvtbl r1,g_out+28
        movb #0xF0,r1
        xorb2 #0xAA,r1
        movzbl r1,g_out+32
        movl #0x10203040,r1
        movw r1,g_w
        movw #0x1020,g_w+2
        movl g_w,g_out+36
        ; 10-13: signed division truncates toward zero; MNEG/MCOM/TST
        movl #-7,r1
        divl3 #3,r1,g_out+40
        mcoml #-2,g_out+44
        mnegl #-2,g_out+48
        clrl g_out+52
        ; 14-15: ADAWI and INC
        clrl -(sp)
        movw #1,(sp)
        adawi #2,(sp)
        movzwl (sp)+,g_out+56
        movl #2,r1
        incl r1
        movl r1,g_out+60
        ; 16-19: EMUL and EDIV
        movl #1000,r1
        movl #1000,r2
        emul r1,r2,#0,r4
        movl r4,g_out+64
        movl #-17,r1
        clrl r3
        movl #-17,r2
        mnegl #1,r3
        movl #5,r1
        ediv r1,r2,r6,r7
        movl r6,g_out+68
        movl r7,g_out+72
        movl r5,g_out+76
        ; 20-24: rotate, shifts and the ADWC carry chain
        movl #0x12345678,r1
        movl r1,g_out+80
        clrl r2
        movl #1,r3
        ashq #-16,r2,r4
        movl r4,g_out+84
        movl #0xFFFFFFFF,r1
        movl #1,r2
        clrl r3
        addl2 r2,r1
        adwc #0,r3
        movl r3,g_out+88
        incl g_out+88
        ashl #-1,#-7,g_out+92
        movl #0x12345678,r1
        rotl #8,r1,r2
        movl r2,g_out+96
        ; 25-30: conversions
        cvtlb #-100,r1
        cvtbl r1,g_out+100
        movw #-7,r1
        cvtwl r1,g_out+104
        movl #0x1234FFF0,r1
        cvtlw r1,r2
        movzwl r2,g_out+108
        movb #-1,r1
        movzbl r1,g_out+112
        cvtwb #1234,r1
        movw #1234,r1
        cvtwl r1,g_out+116
        movl #0x10,r1
        cvtbw r1,r2
        movzbw r2,r3
        movzwl r3,g_out+120
        ; 31-34: byte/word sign and zero extension of extremes
        movb #0x7F,r1
        cvtbl r1,g_out+124
        movw #0x8000,r1
        cvtwl r1,g_out+128
        movw #0xFFFF,r1
        movzwl r1,g_out+132
        movb #0x80,r1
        movzbl r1,g_out+136
        ; 35-36: BIT/CMP/TST through the PSL condition codes (N Z V C = bits 3 2 1 0)
        bitl #4,#3
        movpsl r1
        bicl3 #-16,r1,r2
        movl r2,g_out+140
        movl #5,r1
        cmpl r1,#7
        movpsl r2
        bicl3 #-16,r2,g_out+144
        ; 37-42: quadword and octaword moves, CLRQ/CLRO, PUSHL
        movl #0x11,g_q
        movl #0x22,g_q+4
        movq g_q,r2
        movl r2,g_out+148
        movl r3,g_out+152
        movl #0x33,g_o
        movl #0x44,g_o+12
        movo g_o,r4
        movl r4,g_out+156
        movl r7,g_out+160
        clrq g_q
        movl g_q+4,g_out+164
        clro g_o
        movl g_o+12,g_out+168
        ; 43-47
        pushl #0x77
        movl (sp)+,g_out+172
        movl #40,r1
        addw2 #2,r1
        movl r1,g_out+176
        movl #1,r1
        ashl #3,r1,g_out+180
        movl #0x55,r1
        bitb #0xAA,r1
        movpsl r2
        bicl3 #-16,r2,g_out+184
        movb #0xAA,r1
        xorb3 #0xAE,r1,r2
        movzbl r2,g_out+188
        ; 48-49: SBWC borrow, TST
        clrl r1
        subl2 #1,r1
        clrl r3
        sbwc #0,r3
        movl r3,g_out+192
        tstl #0
        movpsl r2
        bicl3 #-16,r2,g_out+196
    }
#endif
    for (i = 0; i < 50; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
