// AArch64 csel/csinc/csinv/csneg.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x9A830041 0x9A831041 0x9A832041 0x9A832041 0x9A833041 0x9A833041
// EXPECT_WORDS: 0x9A834041 0x9A835041 0x9A836041 0x9A837041 0x9A838041 0x9A839041
// EXPECT_WORDS: 0x9A83A041 0x9A83B041 0x9A83C041 0x9A83D041 0x9A83E041 0x9A83F041
// EXPECT_WORDS: 0x1A83B041 0x1A9FA3E1 0x9A830441 0x9A831441 0x9A832441 0x9A832441
// EXPECT_WORDS: 0x9A833441 0x9A833441 0x9A834441 0x9A835441 0x9A836441 0x9A837441
// EXPECT_WORDS: 0x9A838441 0x9A839441 0x9A83A441 0x9A83B441 0x9A83C441 0x9A83D441
// EXPECT_WORDS: 0x9A83E441 0x9A83F441 0x1A83B441 0x1A9FA7E1 0xDA830041 0xDA831041
// EXPECT_WORDS: 0xDA832041 0xDA832041 0xDA833041 0xDA833041 0xDA834041 0xDA835041
// EXPECT_WORDS: 0xDA836041 0xDA837041 0xDA838041 0xDA839041 0xDA83A041 0xDA83B041
// EXPECT_WORDS: 0xDA83C041 0xDA83D041 0xDA83E041 0xDA83F041 0x5A83B041 0x5A9FA3E1
// EXPECT_WORDS: 0xDA830441 0xDA831441 0xDA832441 0xDA832441 0xDA833441 0xDA833441
// EXPECT_WORDS: 0xDA834441 0xDA835441 0xDA836441 0xDA837441 0xDA838441 0xDA839441
// EXPECT_WORDS: 0xDA83A441 0xDA83B441 0xDA83C441 0xDA83D441 0xDA83E441 0xDA83F441
// EXPECT_WORDS: 0x5A83B441 0x5A9FA7E1
int main() {
#if defined(__aarch64__)
    asm {
        csel x1, x2, x3, eq
        csel x1, x2, x3, ne
        csel x1, x2, x3, cs
        csel x1, x2, x3, hs
        csel x1, x2, x3, cc
        csel x1, x2, x3, lo
        csel x1, x2, x3, mi
        csel x1, x2, x3, pl
        csel x1, x2, x3, vs
        csel x1, x2, x3, vc
        csel x1, x2, x3, hi
        csel x1, x2, x3, ls
        csel x1, x2, x3, ge
        csel x1, x2, x3, lt
        csel x1, x2, x3, gt
        csel x1, x2, x3, le
        csel x1, x2, x3, al
        csel x1, x2, x3, nv
        csel w1, w2, w3, lt
        csel w1, wzr, wzr, ge
        csinc x1, x2, x3, eq
        csinc x1, x2, x3, ne
        csinc x1, x2, x3, cs
        csinc x1, x2, x3, hs
        csinc x1, x2, x3, cc
        csinc x1, x2, x3, lo
        csinc x1, x2, x3, mi
        csinc x1, x2, x3, pl
        csinc x1, x2, x3, vs
        csinc x1, x2, x3, vc
        csinc x1, x2, x3, hi
        csinc x1, x2, x3, ls
        csinc x1, x2, x3, ge
        csinc x1, x2, x3, lt
        csinc x1, x2, x3, gt
        csinc x1, x2, x3, le
        csinc x1, x2, x3, al
        csinc x1, x2, x3, nv
        csinc w1, w2, w3, lt
        csinc w1, wzr, wzr, ge
        csinv x1, x2, x3, eq
        csinv x1, x2, x3, ne
        csinv x1, x2, x3, cs
        csinv x1, x2, x3, hs
        csinv x1, x2, x3, cc
        csinv x1, x2, x3, lo
        csinv x1, x2, x3, mi
        csinv x1, x2, x3, pl
        csinv x1, x2, x3, vs
        csinv x1, x2, x3, vc
        csinv x1, x2, x3, hi
        csinv x1, x2, x3, ls
        csinv x1, x2, x3, ge
        csinv x1, x2, x3, lt
        csinv x1, x2, x3, gt
        csinv x1, x2, x3, le
        csinv x1, x2, x3, al
        csinv x1, x2, x3, nv
        csinv w1, w2, w3, lt
        csinv w1, wzr, wzr, ge
        csneg x1, x2, x3, eq
        csneg x1, x2, x3, ne
        csneg x1, x2, x3, cs
        csneg x1, x2, x3, hs
        csneg x1, x2, x3, cc
        csneg x1, x2, x3, lo
        csneg x1, x2, x3, mi
        csneg x1, x2, x3, pl
        csneg x1, x2, x3, vs
        csneg x1, x2, x3, vc
        csneg x1, x2, x3, hi
        csneg x1, x2, x3, ls
        csneg x1, x2, x3, ge
        csneg x1, x2, x3, lt
        csneg x1, x2, x3, gt
        csneg x1, x2, x3, le
        csneg x1, x2, x3, al
        csneg x1, x2, x3, nv
        csneg w1, w2, w3, lt
        csneg w1, wzr, wzr, ge
    }
#endif
    return 0;
}
