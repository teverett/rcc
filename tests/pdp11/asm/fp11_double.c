// FP11 in double (D) mode and the remaining conversions: LDD, STD, ADDD, SUBD, MULD, DIVD,
// MODD, CMPD, NEGD, ABSD, TSTD, CLRD, LDCID/LDCLF (integer and long sources), STCDI/STCFL,
// LDCDF (double source converted to F in F mode) and STCFD (F accumulator stored as D).
// D format 2.0 is 040400 000000 000000 000000; autoincrement steps 8 bytes in D mode.
// EXPECT_WORDS: 170011
// EXPECT_WORDS: 172422
// EXPECT_WORDS: 171401
// EXPECT_WORDS: 177011
// EXPECT_WORDS: 177667
// EXPECT_WORDS: 176267
// EXPECT_REG: r0 000000
int dsrc[8] = {040300, 0, 0, 0, 040400, 0, 0, 0};
int lng[2] = {1, 0};
int lres[2];
int dres[4];
int out[12];
int want[12] = {7, 5, 2, 5, 8, 0, 4, 3, 0, 8, 0, 0};
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        ldfps #040000
        setd
        seti
        mov #g_dsrc,r2
        ldd (r2)+,ac0
        ldd (r2),ac1
        mov r2,r3
        sub #g_dsrc,r3
        mov r3,g_out+18
        addd ac1,ac0
        muld ac1,ac0
        stcdi ac0,g_out
        subd #040400,ac0
        stcdi ac0,g_out+2
        divd ac1,ac0
        stcdi ac0,g_out+4
        modd ac1,ac0
        stcdi ac1,g_out+6
        cmpd ac1,ac0
        cfcc
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+10
        negd ac1
        tstd ac1
        cfcc
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+8
        absd ac1
        clrd ac2
        tstd ac2
        cfcc
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+12
        ldcid #3,ac3
        stcdi ac3,g_out+14
        setf
        setl
        mov #g_lng,r1
        ldclf (r1),ac0
        stcfl ac0,g_lres
        ldcdf g_dsrc+8,ac2
        stcfd ac2,g_dres
    }
#endif
    for (i = 0; i < 12; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    if (lres[0] != 1 || lres[1] != 0) return 50;
    if (dres[0] != 040400 || dres[1] != 0 || dres[2] != 0 || dres[3] != 0) return 51;
    return 0;
}
