// D_floating instructions: ADD/SUB/MUL/DIV (2 and 3 operand), MOV, MNEG, CMP, TST, CLR,
// CVT to and from byte/word/longword (CVTRDL rounding, CVTDL truncating), ACBD, EMODD,
// POLYD, short floating literals and full-size immediates, on memory operands and the register
// pair r6-r7. Every result is converted to an integer, stored to `out` and compared in C.
// EXPECT_BYTES: 61 8f cc 3e cc cc cc cc cd cc 8f 7a 45 00 10 00 00 00 00 56
// EXPECT_BYTES: 70 0c ef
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
        movd #1.5,g_fa
        addd3 #2.25,g_fa,g_fb
        muld2 #4,g_fb
        cvtdl g_fb,g_out
        subd3 #0.5,#10,g_fb
        cvtrdl g_fb,g_out+4
        cvtdl g_fb,g_out+8
        divd3 #4,#-10,g_fb
        cvtrdl g_fb,g_out+12
        divd2 #2,g_fb
        mnegd g_fb,r6
        muld2 #8,r6
        cvtdl r6,g_out+16
        cmpd #1.5,#2.5
        movpsl r1
        bicl3 #-16,r1,g_out+20
        mnegd #3,r6
        tstd r6
        movpsl r1
        bicl3 #-16,r1,g_out+24
        clrd r6
        tstd r6
        movpsl r1
        bicl3 #-16,r1,g_out+28
        cvtld #-7,r6
        cvtdb r6,r1
        cvtbl r1,g_out+32
        cvtwd #1000,r6
        cvtdw r6,r1
        cvtwl r1,g_out+36
        cvtbd #100,r6
        cvtdl r6,g_out+40
        ; ACBD: 0.5 + 1.0 + 1.5 + 2.0
        clrd g_fb
        movd #0.5,g_fa
    acb_d:
        addd2 g_fa,g_fb
        acbd #2,#0.5,g_fa,acb_d
        cvtdl g_fb,g_out+44
        ; EMODD: 2.5 * 3 = 7.5, integer part 7 and fraction 0.5
        emodd #2.5,#0,#3,r1,r6
        movl r1,g_out+48
        muld2 #10,r6
        cvtdl r6,g_out+52
        ; POLYD: 1*x^2 + 2*x + 3 at x = 2 (the result lands in r0)
        movd #1,g_tab
        movd #2,g_tab+8
        movd #3,g_tab+16
        polyd #2,#2,g_tab
        cvtdl r0,g_out+56
        ; full-size immediates (not short literals)
        addd3 #0.1,#1000.25,r6
        cvtrdl r6,g_out+60
        movd #-123.75,g_fa
        muld3 #4,g_fa,r6
        cvtdl r6,g_out+64
    }
#endif
    for (i = 0; i < 17; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
