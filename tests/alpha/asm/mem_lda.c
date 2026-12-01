// Alpha lda/ldah address arithmetic in every addressing form.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x20220008 0x203EFFF8 0x20220000 0x203F7FFF 0x24220008 0x243EFFF8
// EXPECT_WORDS: 0x24220000 0x243F7FFF
int main() {
#if defined(__alpha__)
    asm {
        lda t0,8(t1)
        lda t0,-8(sp)
        lda t0,(t1)
        lda t0,32767
        ldah t0,8(t1)
        ldah t0,-8(sp)
        ldah t0,(t1)
        ldah t0,32767
    }
#endif
    return 0;
}
