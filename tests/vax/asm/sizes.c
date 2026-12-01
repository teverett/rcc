// The byte and word forms of the integer instructions (ADD/SUB/MUL/DIV/BIS/BIC/XOR 2- and
// 3-operand, BIT, CMP, TST, CLR, INC, DEC, MCOM, MNEG), XORL2/XORL3, the 2-operand floating
// subtracts, and the address aliases MOVAG and PUSHAF/PUSHAD/PUSHAG/PUSHAH; plus a HALT that
// is branched over (every program already ends at the HALT of its entry sequence).
// EXPECT_BYTES: 81 05 51 52
// EXPECT_BYTES: a1 52 51 53
// EXPECT_BYTES: 8b 0f 51 52
// EXPECT_BYTES: ad 8f ea 00 51 52
// EXPECT_BYTES: 11 01 00
// EXPECT_REG: r0 00000000
int out[41];
int want[41] = {12, 16, 0x7E, 0x0108, 0xF0, 0x0F00, 0x55, 0xA5A5, 3, 0x1E0,
                -6, 21, 0x1A, 0xF00, 0xF0F, 8, 4, 0, 8, 4,
                0x3F, 0xFE02, 2, 0xFF, 0xFFFF, 0x0F0F0F0F, 0x3C3C, 8, 8, 4,
                8, 8, 2, 6, 4, 8, 16, 9, -900, -2, -1};
int main() {
    int i;
#if defined(__VAX__)
    asm {
        movl #7,r1
        addb3 #5,r1,r2
        movzbl r2,g_out
        addb2 #4,r2
        movzbl r2,g_out+4
        movw #0x0100,r1
        movw #8,r2
        addw3 r2,r1,r3
        subw3 #0x8A,r3,r4
        movzwl r4,g_out+8
        movzwl r3,g_out+12
        movb #0xFF,r1
        bicb3 #0x0F,r1,r2
        movzbl r2,g_out+16
        movw #0xFFFF,r1
        bicw3 #0xF0FF,r1,r2
        movzwl r2,g_out+20
        movb #0xFF,r1
        bicb2 #0xAA,r1
        movzbl r1,g_out+24
        movw #0xFFFF,r1
        bicw2 #0x5A5A,r1
        movzwl r1,g_out+28
        movb #1,r1
        bisb2 #2,r1
        movzbl r1,g_out+32
        movw #0x100,r1
        bisw3 #0xE0,r1,r2
        movzwl r2,g_out+36
        movb #-2,r1
        mulb3 #3,r1,r2
        cvtbl r2,g_out+40
        movw #3,r1
        mulw2 #7,r1
        cvtwl r1,g_out+44
        movw #0xF0,r1
        xorw3 #0xEA,r1,r2
        movzwl r2,g_out+48
        movw #0xFF0,r1
        xorw2 #0xF0,r1
        movzwl r1,g_out+52
        movb #0x0F,r1
        bisb3 #0x00,r1,r2
        movw #0xF00,r3
        bisw2 r2,r3
        movzwl r3,g_out+56
        ; BITW/CMPB/CMPW/TSTB/TSTW condition codes (N Z V C)
        bitw #0x8000,#0x8000
        movpsl r1
        bicl3 #-16,r1,g_out+60
        cmpb #3,#3
        movpsl r1
        bicl3 #-16,r1,g_out+64
        cmpw #3,#2
        movpsl r1
        bicl3 #-16,r1,g_out+68
        movb #0x80,r1
        tstb r1
        movpsl r2
        bicl3 #-16,r2,g_out+72
        clrw r1
        tstw r1
        movpsl r2
        bicl3 #-16,r2,g_out+76
        ; DIVB/DIVW, INC/DEC, MCOM/MNEG on bytes and words
        movb #0x82,r1
        divb2 #-2,r1
        movzbl r1,g_out+80
        movw #-510,r1
        divw3 #1,r1,r2
        movzwl r2,g_out+84
        movb #9,r1
        divb3 #4,r1,r2
        movzbl r2,g_out+88
        movb #-1,r1
        incb r1
        decb r1
        movzbl r1,g_out+92
        movw #-1,r1
        incw r1
        decw r1
        movzwl r1,g_out+96
        movl #0x0F0F0F0F,r1
        xorl2 #0,r1
        movl r1,g_out+100
        movw #6,r1
        divw2 #2,r1
        movw #0xC3C3,r2
        mcomw r2,r3
        movzwl r3,g_out+104
        movb #-8,r1
        mnegb r1,r2
        movzbl r2,g_out+108
        movw #-8,r1
        mnegw r1,r2
        movzwl r2,g_out+112
        mcomb #0xFB,r2
        movzbl r2,g_out+116
        ; address aliases: MOVAG, PUSHAD, PUSHAF, PUSHAG and PUSHAH scale an index by 8, 8, 4, 8, 16
        movl #1,r1
        clrl r6
        movag (r6)[r1],g_out+120
        pushad (r6)[r1]
        movl (sp)+,g_out+124
        pushaf (r6)[r1]
        movl (sp)+,g_out+136
        pushag (r6)[r1]
        movl (sp)+,g_out+140
        pushah (r6)[r1]
        movl (sp)+,g_out+144
        ; SUBF2/SUBD2/SUBG2/SUBH2
        movf #8,r2
        subf2 #2,r2
        cvtfl r2,r8
        movd #6,r6
        subd2 #2,r6
        cvtdl r6,r4
        addl2 r4,r8
        movg #6,r2
        subg2 #4,r2
        cvtgl r2,g_out+128
        movh #9,r4
        subh2 #3,r4
        cvthl r4,g_out+132
        decl r8
        xorl3 #0,r8,g_out+148
        movw #-300,r1
        mulw3 #3,r1,r2
        cvtwl r2,g_out+152
        movb #10,r1
        subb2 #12,r1
        cvtbl r1,g_out+156
        movw #1000,r1
        subw2 #1001,r1
        cvtwl r1,g_out+160
        brb past_halt
        halt
    past_halt:
    }
#endif
    for (i = 0; i < 41; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
