// ARM halfword multiplies (smla<x><y>, smul<x><y>, smlal<x><y>, smlaw<y>, smulw<y>).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE1014382 0xE1610382 0xE1421483 0xE10143C2 0xE16103C2 0xE14214C3
// EXPECT_WORDS: 0xE10143A2 0xE16103A2 0xE14214A3 0xE10143E2 0xE16103E2 0xE14214E3
// EXPECT_WORDS: 0xE1214382 0xE12103A2 0xE12143C2 0xE12103E2
int main() {
#if defined(__ARMV7A__)
    asm {
        smlabb r1, r2, r3, r4
        smulbb r1, r2, r3
        smlalbb r1, r2, r3, r4
        smlabt r1, r2, r3, r4
        smulbt r1, r2, r3
        smlalbt r1, r2, r3, r4
        smlatb r1, r2, r3, r4
        smultb r1, r2, r3
        smlaltb r1, r2, r3, r4
        smlatt r1, r2, r3, r4
        smultt r1, r2, r3
        smlaltt r1, r2, r3, r4
        smlawb r1, r2, r3, r4
        smulwb r1, r2, r3
        smlawt r1, r2, r3, r4
        smulwt r1, r2, r3
    }
#endif
    return 0;
}
