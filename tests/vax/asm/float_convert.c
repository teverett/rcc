// Conversions between the floating formats: CVTFD/CVTDF, CVTFG/CVTGF, CVTFH/CVTHF, CVTDH/CVTHD,
// CVTGH/CVTHG. 2.75 survives every round trip exactly; D_floating 0.1 rounds to the same
// F_floating bits as the F_floating immediate #0.1, and H_floating 0.1 to the same G_floating
// bits as #0.1 written for a G_floating operand.
// EXPECT_BYTES: 56 ef
// EXPECT_BYTES: fd 99 ef
// EXPECT_BYTES: fd 98 ef
// EXPECT_BYTES: fd 32 ef
// EXPECT_BYTES: fd 56 ef
// EXPECT_BYTES: fd f6 ef
// EXPECT_BYTES: fd f7 ef
// EXPECT_BYTES: fd 76 ef
// EXPECT_REG: r0 00000000
int out[12];
int want[12] = {11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 1, 1};
int f[4];
int d[4];
int g[4];
int h[4];
int main() {
    int i;
#if defined(__VAX__)
    asm {
        movf #2.75,g_f
        cvtfd g_f,g_d
        muld3 #4,g_d,r2
        cvtdl r2,g_out
        cvtdf g_d,r1
        mulf2 #4,r1
        cvtfl r1,g_out+4
        cvtfg g_f,g_g
        mulg3 #4,g_g,r2
        cvtgl r2,g_out+8
        cvtgf g_g,r1
        mulf2 #4,r1
        cvtfl r1,g_out+12
        cvtfh g_f,g_h
        mulh3 #4,g_h,r4
        cvthl r4,g_out+16
        cvthf g_h,r1
        mulf2 #4,r1
        cvtfl r1,g_out+20
        movd #2.75,g_d
        cvtdh g_d,g_h
        cvthd g_h,r2
        muld2 #4,r2
        cvtdl r2,g_out+24
        movg #2.75,g_g
        cvtgh g_g,g_h
        cvthg g_h,r2
        mulg2 #4,r2
        cvtgl r2,g_out+28
        cvthl g_h,r1
        mull3 #4,r1,r1
        addl3 #3,r1,g_out+32
        movh #2.75,r4
        cvthg r4,r2
        mulg2 #4,r2
        cvtgl r2,g_out+36
        ; rounding to the narrower format
        movd #0.1,r2
        cvtdf r2,r1
        cmpl r1,#0xCCCD3ECC
        bneq round1
        movl #1,g_out+40
    round1:
        movh #0.1,r4
        cvthg r4,r2
        movg #0.1,g_g
        cmpl r2,g_g
        bneq round2
        cmpl r3,g_g+4
        bneq round2
        movl #1,g_out+44
    round2:
    }
#endif
    for (i = 0; i < 12; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
