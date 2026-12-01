// AArch64 madd/msub/mul/mneg.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x9B031041 0x1B031041 0x9B1F77C0 0x9B039041 0x1B039041 0x9B1FF7C0
// EXPECT_WORDS: 0x9B037C41 0x1B037C41 0x9B1E7FE0 0x9B03FC41 0x1B03FC41 0x9B1EFFE0
int main() {
#if defined(__aarch64__)
    asm {
        madd x1, x2, x3, x4
        madd w1, w2, w3, w4
        madd x0, x30, xzr, x29
        msub x1, x2, x3, x4
        msub w1, w2, w3, w4
        msub x0, x30, xzr, x29
        mul x1, x2, x3
        mul w1, w2, w3
        mul x0, xzr, x30
        mneg x1, x2, x3
        mneg w1, w2, w3
        mneg x0, xzr, x30
    }
#endif
    return 0;
}
