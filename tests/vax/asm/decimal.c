// The decimal string instructions on packed decimal strings built by CVTLP and read back by
// CVTPL: ADDP4/ADDP6, SUBP4/SUBP6, MULP, DIVP, CMPP3/CMPP4, MOVP, ASHP (shifting left, and right
// with rounding), CVTPS/CVTSP (leading separate numeric), CVTPT/CVTTP (trailing numeric through a
// translation table) and EDITPC (EO$MOVE filling insignificant digits with blanks, and with
// EO$SET_SIGNIF keeping the zeros).
// EXPECT_BYTES: f9 8f 7b 00 00 00 05 ef
// EXPECT_BYTES: 20 05 ef
// EXPECT_BYTES: 36 05 ef
// EXPECT_BYTES: 38 05 ef
// EXPECT_REG: r0 00000000
int out[22];
int want[22] = {78, 33, 123, 168, -5535, 123, 0, 8, 123, 12300, 13,
                45, 53, -45, 51, 50, 123, 32, 49, 48, 51, 4};
char p1[4];
char p2[4];
char p3[6];
char p4[6];
char p5[4];
char sep[6];
char trail[6];
char edit[6];
char ptab[256];
char ttab[256];
char pat1[2] = {0x95, 0};
char pat2[3] = {3, 0x95, 0};
int main() {
    int i;
#if defined(__VAX__)
    asm {
        cvtlp #123,#5,g_p1
        cvtlp #-45,#5,g_p2
        addp4 #5,g_p2,#5,g_p1
        cvtpl #5,g_p1,g_out
        addp6 #5,g_p1,#5,g_p2,#7,g_p3
        cvtpl #7,g_p3,g_out+4
        subp4 #5,g_p2,#5,g_p1
        cvtpl #5,g_p1,g_out+8
        subp6 #5,g_p2,#5,g_p1,#7,g_p3
        cvtpl #7,g_p3,g_out+12
        mulp #5,g_p1,#5,g_p2,#9,g_p3
        cvtpl #9,g_p3,g_out+16
        divp #5,g_p2,#9,g_p3,#7,g_p4
        cvtpl #7,g_p4,g_out+20
        ; CMPP3/CMPP4 set N and Z like a signed compare (123 vs -45, then -45 vs 123)
        cmpp3 #5,g_p1,g_p2
        movpsl r1
        bicl3 #-16,r1,g_out+24
        cmpp4 #5,g_p2,#5,g_p1
        movpsl r1
        bicl3 #-16,r1,g_out+28
        movp #5,g_p1,g_p4
        cvtpl #5,g_p4,g_out+32
        ; ASHP: 123 shifted left 2 digits; 127 shifted right 1 digit, rounded with 5
        ashp #2,#5,g_p1,#0,#7,g_p3
        cvtpl #7,g_p3,g_out+36
        cvtlp #127,#5,g_p5
        ashp #-1,#5,g_p5,#5,#5,g_p3
        cvtpl #5,g_p3,g_out+40
        ; CVTPS: -45 as "-00045"; CVTSP back
        cvtps #5,g_p2,#5,g_sep
        movzbl g_sep,g_out+44
        movzbl g_sep+5,g_out+48
        cvtsp #5,g_sep,#5,g_p4
        cvtpl #5,g_p4,g_out+52
        ; CVTPT: 123's last packed byte 0x3C (digit 3, sign +) translates to '3'; CVTTP reverses it
        movb #51,g_ptab+0x3C
        cvtpt #5,g_p1,g_ptab,#5,g_trail
        movzbl g_trail+4,g_out+56
        movzbl g_trail+3,g_out+60
        movb #0x3C,g_ttab+51
        cvttp #5,g_trail,g_ttab,#5,g_p4
        cvtpl #5,g_p4,g_out+64
        ; EDITPC: "  123" (blank fill), then "00123" with significance set from the start
        editpc #5,g_p1,g_pat1,g_edit
        movzbl g_edit,g_out+68
        movzbl g_edit+2,g_out+72
        editpc #5,g_p1,g_pat2,g_edit
        movzbl g_edit,g_out+76
        movzbl g_edit+4,g_out+80
        moval g_edit,r1
        subl3 r1,r5,g_out+84
        subl2 #1,g_out+84
    }
#endif
    for (i = 0; i < 22; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
