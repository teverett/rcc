// PDP-11/70 FP11 floating point: SETF/SETD/SETI/SETL, LDF/STF, ADDF, SUBF, MULF, DIVF, MODF,
// CMPF, NEGF, ABSF, TSTF, CLRF, CFCC, LDEXP/STEXP, LDCIF/STCFI (and their L/D spellings),
// LDCFD/STCDF format conversion, LDFPS/STFPS and STST, with accumulator, autoincrement (4 bytes
// in F mode), immediate (one word) and memory operands. F format 1.5 is 040300 000000.
// EXPECT_WORDS: 172422
// EXPECT_WORDS: 172512
// EXPECT_WORDS: 172001
// EXPECT_WORDS: 175467
// EXPECT_WORDS: 173401
// EXPECT_WORDS: 170000
// EXPECT_WORDS: 170001 170002
// EXPECT_REG: r0 000000
int fsrc[4] = {040300, 0, 040400, 0};
int fres[2];
int dres[4];
int lng[2] = {0, 7};
int lres[2];
int gres[2];
int st[2];
int out[16];
int want[16] = {7, 5, 040440, 0, 8, 8, 2, 3, 3, 4, 8, 4, 0300, 4, 0, 0};
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        ldfps #040000
        setf
        seti
        mov #g_fsrc,r2
        ldf (r2)+,ac0
        ldf (r2),ac1
        addf ac1,ac0
        mulf ac1,ac0
        stcfi ac0,g_out
        subf #040400,ac0
        stcfi ac0,g_out+2
        divf ac1,ac0
        stf ac0,g_fres
        mov g_fres,g_out+4
        mov g_fres+2,g_out+6
        cmpf ac1,ac0
        cfcc
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+8
        negf ac0
        tstf ac0
        cfcc
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+10
        absf ac0
        stcfi ac0,r1
        mov r1,g_out+12
        modf #040300,ac0
        stcfi ac1,g_out+14
        mulf #040600,ac0
        stcfi ac0,g_out+16
        clrf ac2
        tstf ac2
        cfcc
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+18
        ldf #040200,ac1
        ldexp #4,ac1
        stcfi ac1,g_out+20
        stexp ac1,r1
        mov r1,g_out+22
        setd
        setl
        stfps r1
        bic #0177477,r1
        mov r1,g_out+24
        ldcfd g_fsrc+4,ac0
        std ac0,g_dres
        stcdf ac0,g_gres
        ldcld g_lng,ac3
        stcdl ac3,g_lres
        setf
        seti
        ldcif #3,ac0
        divf #0,ac0
        stst g_st
        mov g_st,g_out+26
    }
#endif
    for (i = 0; i < 16; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    if (dres[0] != 040400 || dres[1] != 0 || dres[2] != 0 || dres[3] != 0) return 50;
    if (gres[0] != 040400 || gres[1] != 0) return 51;
    if (lres[0] != 0 || lres[1] != 7) return 52;
    return 0;
}
