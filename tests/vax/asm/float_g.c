// G_floating instructions: ADD/SUB/MUL/DIV (2 and 3 operand), MOV, MNEG, CMP, TST, CLR,
// CVT to and from byte/word/longword (CVTRGL rounding, CVTGL truncating), ACBG, EMODG,
// POLYG, short floating literals and full-size immediates, on memory operands and the register
// pair r6-r7. Every result is converted to an integer, stored to `out` and compared in C.
// EXPECT_BYTES: fd 41 8f d9 3f 99 99 99 99 9a 99 8f af 40 00 42 00 00 00 00 56
// EXPECT_BYTES: fd 50 0c ef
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
        movg #1.5,g_fa
        addg3 #2.25,g_fa,g_fb
        mulg2 #4,g_fb
        cvtgl g_fb,g_out
        subg3 #0.5,#10,g_fb
        cvtrgl g_fb,g_out+4
        cvtgl g_fb,g_out+8
        divg3 #4,#-10,g_fb
        cvtrgl g_fb,g_out+12
        divg2 #2,g_fb
        mnegg g_fb,r6
        mulg2 #8,r6
        cvtgl r6,g_out+16
        cmpg #1.5,#2.5
        movpsl r1
        bicl3 #-16,r1,g_out+20
        mnegg #3,r6
        tstg r6
        movpsl r1
        bicl3 #-16,r1,g_out+24
        clrg r6
        tstg r6
        movpsl r1
        bicl3 #-16,r1,g_out+28
        cvtlg #-7,r6
        cvtgb r6,r1
        cvtbl r1,g_out+32
        cvtwg #1000,r6
        cvtgw r6,r1
        cvtwl r1,g_out+36
        cvtbg #100,r6
        cvtgl r6,g_out+40
        ; ACBG: 0.5 + 1.0 + 1.5 + 2.0
        clrg g_fb
        movg #0.5,g_fa
    acb_g:
        addg2 g_fa,g_fb
        acbg #2,#0.5,g_fa,acb_g
        cvtgl g_fb,g_out+44
        ; EMODG: 2.5 * 3 = 7.5, integer part 7 and fraction 0.5
        emodg #2.5,#0,#3,r1,r6
        movl r1,g_out+48
        mulg2 #10,r6
        cvtgl r6,g_out+52
        ; POLYG: 1*x^2 + 2*x + 3 at x = 2 (the result lands in r0)
        movg #1,g_tab
        movg #2,g_tab+8
        movg #3,g_tab+16
        polyg #2,#2,g_tab
        cvtgl r0,g_out+56
        ; full-size immediates (not short literals)
        addg3 #0.1,#1000.25,r6
        cvtrgl r6,g_out+60
        movg #-123.75,g_fa
        mulg3 #4,g_fa,r6
        cvtgl r6,g_out+64
    }
#endif
    for (i = 0; i < 17; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
