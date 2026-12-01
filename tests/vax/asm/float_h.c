// H_floating instructions: ADD/SUB/MUL/DIV (2 and 3 operand), MOV, MNEG, CMP, TST, CLR,
// CVT to and from byte/word/longword (CVTRHL rounding, CVTHL truncating), ACBH, EMODH,
// POLYH, short floating literals and full-size immediates, on memory operands and the register
// quad r6-r9. Every result is converted to an integer, stored to `out` and compared in C.
// EXPECT_BYTES: fd 61 8f fd 3f 99 99 99 99 99 99 99 99 99 99 99 99 9a 99 8f 0a 40 20 f4 00 00 00 00 00 00 00 00 00 00 00 00 56
// EXPECT_BYTES: fd 70 0c ef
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
        movh #1.5,g_fa
        addh3 #2.25,g_fa,g_fb
        mulh2 #4,g_fb
        cvthl g_fb,g_out
        subh3 #0.5,#10,g_fb
        cvtrhl g_fb,g_out+4
        cvthl g_fb,g_out+8
        divh3 #4,#-10,g_fb
        cvtrhl g_fb,g_out+12
        divh2 #2,g_fb
        mnegh g_fb,r6
        mulh2 #8,r6
        cvthl r6,g_out+16
        cmph #1.5,#2.5
        movpsl r1
        bicl3 #-16,r1,g_out+20
        mnegh #3,r6
        tsth r6
        movpsl r1
        bicl3 #-16,r1,g_out+24
        clrh r6
        tsth r6
        movpsl r1
        bicl3 #-16,r1,g_out+28
        cvtlh #-7,r6
        cvthb r6,r1
        cvtbl r1,g_out+32
        cvtwh #1000,r6
        cvthw r6,r1
        cvtwl r1,g_out+36
        cvtbh #100,r6
        cvthl r6,g_out+40
        ; ACBH: 0.5 + 1.0 + 1.5 + 2.0
        clrh g_fb
        movh #0.5,g_fa
    acb_h:
        addh2 g_fa,g_fb
        acbh #2,#0.5,g_fa,acb_h
        cvthl g_fb,g_out+44
        ; EMODH: 2.5 * 3 = 7.5, integer part 7 and fraction 0.5
        emodh #2.5,#0,#3,r1,r6
        movl r1,g_out+48
        mulh2 #10,r6
        cvthl r6,g_out+52
        ; POLYH: 1*x^2 + 2*x + 3 at x = 2 (the result lands in r0)
        movh #1,g_tab
        movh #2,g_tab+16
        movh #3,g_tab+32
        polyh #2,#2,g_tab
        cvthl r0,g_out+56
        ; full-size immediates (not short literals)
        addh3 #0.1,#1000.25,r6
        cvtrhl r6,g_out+60
        movh #-123.75,g_fa
        mulh3 #4,g_fa,r6
        cvthl r6,g_out+64
    }
#endif
    for (i = 0; i < 17; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
