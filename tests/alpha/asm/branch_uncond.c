// Alpha br/bsr with and without an explicit link register.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0xC3FFFFFF 0xC03FFFFF 0xD35FFFFF 0xD03FFFFF
int main() {
#if defined(__alpha__)
    asm {
        branch_uncond_0: br branch_uncond_0
        branch_uncond_1: br t0,branch_uncond_1
        branch_uncond_2: bsr branch_uncond_2
        branch_uncond_3: bsr t0,branch_uncond_3
    }
#endif
    return 0;
}
