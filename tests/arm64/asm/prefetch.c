// AArch64 prfm/prfum.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD8000040 0xD503201F 0xD8000015 0xF9800440 0xF9800441 0xF9800442
// EXPECT_WORDS: 0xF9800443 0xF9800444 0xF9800445 0xF9800448 0xF9800449 0xF980044A
// EXPECT_WORDS: 0xF980044B 0xF980044C 0xF980044D 0xF9800450 0xF9800451 0xF9800452
// EXPECT_WORDS: 0xF9800453 0xF9800454 0xF9800455 0xF9800040 0xF9BFFFFF 0xF8A37847
// EXPECT_WORDS: 0xF8A3C842 0xF8A36850 0xF8800040 0xF8900040 0xF88FF040 0xF88013F6
int main() {
#if defined(__aarch64__)
    asm {
        prfm pldl1keep, T0
        nop
        T0:
        T1:
        prfm pstl3strm, T1
        prfm pldl1keep, [x2+8]
        prfm pldl1strm, [x2+8]
        prfm pldl2keep, [x2+8]
        prfm pldl2strm, [x2+8]
        prfm pldl3keep, [x2+8]
        prfm pldl3strm, [x2+8]
        prfm plil1keep, [x2+8]
        prfm plil1strm, [x2+8]
        prfm plil2keep, [x2+8]
        prfm plil2strm, [x2+8]
        prfm plil3keep, [x2+8]
        prfm plil3strm, [x2+8]
        prfm pstl1keep, [x2+8]
        prfm pstl1strm, [x2+8]
        prfm pstl2keep, [x2+8]
        prfm pstl2strm, [x2+8]
        prfm pstl3keep, [x2+8]
        prfm pstl3strm, [x2+8]
        prfm 0, [x2]
        prfm 31, [sp+32760]
        prfm 7, [x2+x3 lsl 3]
        prfm pldl2keep, [x2+w3 sxtw]
        prfm pstl1keep, [x2+x3]
        prfum pldl1keep, [x2]
        prfum pldl1keep, [x2-256]
        prfum pldl1keep, [x2+255]
        prfum 22, [sp+1]
    }
#endif
    return 0;
}
