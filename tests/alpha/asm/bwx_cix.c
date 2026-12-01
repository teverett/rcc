// Alpha BWX sign extension and CIX bit counts.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x73E20003 0x73E20023 0x73E20603 0x73E20643 0x73E20663
int main() {
#if defined(__alpha__)
    asm {
        sextb t1,t2
        sextw t1,t2
        ctpop t1,t2
        ctlz t1,t2
        cttz t1,t2
    }
#endif
    return 0;
}
