// ARM sign/zero extend and extend-and-add.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE6AF1072 0xE6AF1472 0xE6AF1872 0xE6AF1C72 0xE6BF1072 0xE6BF1472
// EXPECT_WORDS: 0xE6BF1872 0xE6BF1C72 0xE68F1072 0xE68F1472 0xE68F1872 0xE68F1C72
// EXPECT_WORDS: 0xE6EF1072 0xE6EF1472 0xE6EF1872 0xE6EF1C72 0xE6FF1072 0xE6FF1472
// EXPECT_WORDS: 0xE6FF1872 0xE6FF1C72 0xE6CF1072 0xE6CF1472 0xE6CF1872 0xE6CF1C72
// EXPECT_WORDS: 0xE6A21073 0xE6A21473 0xE6A21873 0xE6A21C73 0xE6B21073 0xE6B21473
// EXPECT_WORDS: 0xE6B21873 0xE6B21C73 0xE6821073 0xE6821473 0xE6821873 0xE6821C73
// EXPECT_WORDS: 0xE6E21073 0xE6E21473 0xE6E21873 0xE6E21C73 0xE6F21073 0xE6F21473
// EXPECT_WORDS: 0xE6F21873 0xE6F21C73 0xE6C21073 0xE6C21473 0xE6C21873 0xE6C21C73
int main() {
#if defined(__ARMV7A__)
    asm {
        sxtb r1, r2
        sxtb r1, r2, ror 8
        sxtb r1, r2, ror 16
        sxtb r1, r2, ror 24
        sxth r1, r2
        sxth r1, r2, ror 8
        sxth r1, r2, ror 16
        sxth r1, r2, ror 24
        sxtb16 r1, r2
        sxtb16 r1, r2, ror 8
        sxtb16 r1, r2, ror 16
        sxtb16 r1, r2, ror 24
        uxtb r1, r2
        uxtb r1, r2, ror 8
        uxtb r1, r2, ror 16
        uxtb r1, r2, ror 24
        uxth r1, r2
        uxth r1, r2, ror 8
        uxth r1, r2, ror 16
        uxth r1, r2, ror 24
        uxtb16 r1, r2
        uxtb16 r1, r2, ror 8
        uxtb16 r1, r2, ror 16
        uxtb16 r1, r2, ror 24
        sxtab r1, r2, r3
        sxtab r1, r2, r3, ror 8
        sxtab r1, r2, r3, ror 16
        sxtab r1, r2, r3, ror 24
        sxtah r1, r2, r3
        sxtah r1, r2, r3, ror 8
        sxtah r1, r2, r3, ror 16
        sxtah r1, r2, r3, ror 24
        sxtab16 r1, r2, r3
        sxtab16 r1, r2, r3, ror 8
        sxtab16 r1, r2, r3, ror 16
        sxtab16 r1, r2, r3, ror 24
        uxtab r1, r2, r3
        uxtab r1, r2, r3, ror 8
        uxtab r1, r2, r3, ror 16
        uxtab r1, r2, r3, ror 24
        uxtah r1, r2, r3
        uxtah r1, r2, r3, ror 8
        uxtah r1, r2, r3, ror 16
        uxtah r1, r2, r3, ror 24
        uxtab16 r1, r2, r3
        uxtab16 r1, r2, r3, ror 8
        uxtab16 r1, r2, r3, ror 16
        uxtab16 r1, r2, r3, ror 24
    }
#endif
    return 0;
}
