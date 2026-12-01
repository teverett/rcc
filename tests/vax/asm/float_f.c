// F_floating instructions: ADD/SUB/MUL/DIV (2 and 3 operand), MOV, MNEG, CMP, TST, CLR,
// CVT to and from byte/word/longword (CVTRFL rounding, CVTFL truncating), ACBF, EMODF,
// POLYF, short floating literals and full-size immediates, on memory operands and the register
// r6. Every result is converted to an integer, stored to `out` and compared in C.
// EXPECT_BYTES: 41 8f cc 3e cd cc 8f 7a 45 00 10 56
// EXPECT_BYTES: 50 0c ef
// EXPECT_REG: r0 00000000
int out[17];
int want[17] = {15, 10, 9, -3, 10, 8, 8, 4, -7, 1000, 100, 5, 7, 5, 11, 1000, -495};
int fa[4];
int fb[4];
int tab[12];
int main() {
    int i;
#if defined(__VAX__)
    asm {
        movf #1.5,g_fa
        addf3 #2.25,g_fa,g_fb
        mulf2 #4,g_fb
        cvtfl g_fb,g_out
        subf3 #0.5,#10,g_fb
        cvtrfl g_fb,g_out+4
        cvtfl g_fb,g_out+8
        divf3 #4,#-10,g_fb
        cvtrfl g_fb,g_out+12
        divf2 #2,g_fb
        mnegf g_fb,r6
        mulf2 #8,r6
        cvtfl r6,g_out+16
        cmpf #1.5,#2.5
        movpsl r1
        bicl3 #-16,r1,g_out+20
        mnegf #3,r6
        tstf r6
        movpsl r1
        bicl3 #-16,r1,g_out+24
        clrf r6
        tstf r6
        movpsl r1
        bicl3 #-16,r1,g_out+28
        cvtlf #-7,r6
        cvtfb r6,r1
        cvtbl r1,g_out+32
        cvtwf #1000,r6
        cvtfw r6,r1
        cvtwl r1,g_out+36
        cvtbf #100,r6
        cvtfl r6,g_out+40
        ; ACBF: 0.5 + 1.0 + 1.5 + 2.0
        clrf g_fb
        movf #0.5,g_fa
    acb_f:
        addf2 g_fa,g_fb
        acbf #2,#0.5,g_fa,acb_f
        cvtfl g_fb,g_out+44
        ; EMODF: 2.5 * 3 = 7.5, integer part 7 and fraction 0.5
        emodf #2.5,#0,#3,r1,r6
        movl r1,g_out+48
        mulf2 #10,r6
        cvtfl r6,g_out+52
        ; POLYF: 1*x^2 + 2*x + 3 at x = 2 (the result lands in r0)
        movf #1,g_tab
        movf #2,g_tab+4
        movf #3,g_tab+8
        polyf #2,#2,g_tab
        cvtfl r0,g_out+56
        ; full-size immediates (not short literals)
        addf3 #0.1,#1000.25,r6
        cvtrfl r6,g_out+60
        movf #-123.75,g_fa
        mulf3 #4,g_fa,r6
        cvtfl r6,g_out+64
    }
#endif
    for (i = 0; i < 17; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
