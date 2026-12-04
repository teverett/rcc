// NS32081/NS32381 floating-point instructions from a C asm block: format 11 (ADD/SUB/MUL/DIV/
// MOV/CMP/NEG/ABS in single and long), format 9 (MOVif, MOVLF/MOVFL, ROUND/TRUNC/FLOOR, LFSR/
// SFSR) and the NS32381's format 12 (REM/SQRT/POLY/DOT/SCALB/LOGB/ATAN2/SICOS), with IEEE
// immediates stored most significant byte first. None of it runs: a BR skips the block.
// EXPECT_BYTES: be 81 a0 3f c0 00 00
// EXPECT_BYTES: 3e 83 08
// EXPECT_BYTES: 3e a7 08
// EXPECT_BYTES: fe 84 08
// EXPECT_BYTES: 3e 37 01
// EXPECT_BYTES: 3e 9b 08
int main() {
#if defined(__NS32K__)
    asm {
        br skip
        addf $1.5, f2
        subl f0, f2
        mulf f1, f3
        divl $2.0, f4
        movf f0, f1
        cmpl f2, f4
        negf f1, f2
        absl f0, f6
        movdl r1, f2
        movbf $3, f0
        movlf f2, f1
        movfl f1, f2
        roundfd f1, r2
        trunclw f2, r3
        floorfb f1, r4
        lfsr r1
        sfsr r4
        remf f1, f2
        sqrtl f1, f2
        polyf f1, f2
        dotl f2, f4
        scalbf f1, f2
        logbl f2, f4
        atan2f f1, f2
        sicosl f2, f4
    skip:
    }
#endif
    return 0;
}
