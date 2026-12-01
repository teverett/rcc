// AArch64 sys/sysl and the ic/dc/at/tlbi aliases.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD508751F 0xD50B7B20 0xD50FFFFE 0xD5280000 0xD52FFFFE 0xD508711F
// EXPECT_WORDS: 0xD508751F 0xD50B7529 0xD50B7429 0xD5087629 0xD5087649 0xD50B7A29
// EXPECT_WORDS: 0xD5087A49 0xD50B7B29 0xD50B7E29 0xD5087E49 0xD5087809 0xD5087829
// EXPECT_WORDS: 0xD5087849 0xD5087869 0xD50C7809 0xD50C7829 0xD50E7809 0xD50E7829
// EXPECT_WORDS: 0xD508831F 0xD5088329 0xD5088349 0xD5088369 0xD50883A9 0xD50883E9
// EXPECT_WORDS: 0xD508871F 0xD5088729 0xD5088749 0xD5088769 0xD50887A9 0xD50887E9
// EXPECT_WORDS: 0xD50C871F 0xD50C879F 0xD50C831F 0xD50C839F 0xD50C8729 0xD50E871F
// EXPECT_WORDS: 0xD50E831F 0xD50E8729
int main() {
#if defined(__aarch64__)
    asm {
        sys 0, c7, c5, 0
        sys 3, c7, c11, 1, x0
        sys 7, c15, c15, 7, x30
        sysl x0, 0, c0, c0, 0
        sysl x30, 7, c15, c15, 7
        ic ialluis
        ic iallu
        ic ivau, x9
        dc zva, x9
        dc ivac, x9
        dc isw, x9
        dc cvac, x9
        dc csw, x9
        dc cvau, x9
        dc civac, x9
        dc cisw, x9
        at s1e1r, x9
        at s1e1w, x9
        at s1e0r, x9
        at s1e0w, x9
        at s1e2r, x9
        at s1e2w, x9
        at s1e3r, x9
        at s1e3w, x9
        tlbi vmalle1is
        tlbi vae1is, x9
        tlbi aside1is, x9
        tlbi vaae1is, x9
        tlbi vale1is, x9
        tlbi vaale1is, x9
        tlbi vmalle1
        tlbi vae1, x9
        tlbi aside1, x9
        tlbi vaae1, x9
        tlbi vale1, x9
        tlbi vaale1, x9
        tlbi alle2
        tlbi alle1
        tlbi alle2is
        tlbi alle1is
        tlbi vae2, x9
        tlbi alle3
        tlbi alle3is
        tlbi vae3, x9
    }
#endif
    return 0;
}
