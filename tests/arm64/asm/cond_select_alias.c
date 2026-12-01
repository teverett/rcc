// AArch64 cset/csetm/cinc/cinv/cneg.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x9A9F17E1 0x9A9F07E1 0x9A9F37E1 0x9A9F37E1 0x9A9F27E1 0x9A9F27E1
// EXPECT_WORDS: 0x9A9F57E1 0x9A9F47E1 0x9A9F77E1 0x9A9F67E1 0x9A9F97E1 0x9A9F87E1
// EXPECT_WORDS: 0x9A9FB7E1 0x9A9FA7E1 0x9A9FD7E1 0x9A9FC7E1 0x1A9FA7E1 0x1A9F97E0
// EXPECT_WORDS: 0xDA9F13E1 0xDA9F03E1 0xDA9F33E1 0xDA9F33E1 0xDA9F23E1 0xDA9F23E1
// EXPECT_WORDS: 0xDA9F53E1 0xDA9F43E1 0xDA9F73E1 0xDA9F63E1 0xDA9F93E1 0xDA9F83E1
// EXPECT_WORDS: 0xDA9FB3E1 0xDA9FA3E1 0xDA9FD3E1 0xDA9FC3E1 0x5A9FA3E1 0x5A9F93E0
// EXPECT_WORDS: 0x9A821441 0x9A820441 0x9A823441 0x9A822441 0x9A82D441 0x9A82C441
// EXPECT_WORDS: 0x1A825441 0xDA821041 0xDA820041 0xDA823041 0xDA822041 0xDA82D041
// EXPECT_WORDS: 0xDA82C041 0x5A825041 0xDA821441 0xDA820441 0xDA823441 0xDA822441
// EXPECT_WORDS: 0xDA82D441 0xDA82C441 0x5A825441
int main() {
#if defined(__aarch64__)
    asm {
        cset x1, eq
        cset x1, ne
        cset x1, cs
        cset x1, hs
        cset x1, cc
        cset x1, lo
        cset x1, mi
        cset x1, pl
        cset x1, vs
        cset x1, vc
        cset x1, hi
        cset x1, ls
        cset x1, ge
        cset x1, lt
        cset x1, gt
        cset x1, le
        cset w1, lt
        cset w0, hi
        csetm x1, eq
        csetm x1, ne
        csetm x1, cs
        csetm x1, hs
        csetm x1, cc
        csetm x1, lo
        csetm x1, mi
        csetm x1, pl
        csetm x1, vs
        csetm x1, vc
        csetm x1, hi
        csetm x1, ls
        csetm x1, ge
        csetm x1, lt
        csetm x1, gt
        csetm x1, le
        csetm w1, lt
        csetm w0, hi
        cinc x1, x2, eq
        cinc x1, x2, ne
        cinc x1, x2, hs
        cinc x1, x2, lo
        cinc x1, x2, gt
        cinc x1, x2, le
        cinc w1, w2, mi
        cinv x1, x2, eq
        cinv x1, x2, ne
        cinv x1, x2, hs
        cinv x1, x2, lo
        cinv x1, x2, gt
        cinv x1, x2, le
        cinv w1, w2, mi
        cneg x1, x2, eq
        cneg x1, x2, ne
        cneg x1, x2, hs
        cneg x1, x2, lo
        cneg x1, x2, gt
        cneg x1, x2, le
        cneg w1, w2, mi
    }
#endif
    return 0;
}
