// AArch64 load-acquire/store-release.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xC8DFFC41 0x88DFFC41 0xC8DFFFFE 0xC8DFFC1F 0xC8DFFC41 0xC89FFC41
// EXPECT_WORDS: 0x889FFC41 0xC89FFFFE 0xC89FFC1F 0xC89FFC41 0x08DFFC41 0x08DFFFFE
// EXPECT_WORDS: 0x089FFC41 0x089FFFFE 0x48DFFC41 0x48DFFFFE 0x489FFC41 0x489FFFFE
int main() {
#if defined(__aarch64__)
    asm {
        ldar x1, [x2]
        ldar w1, [x2]
        ldar x30, [sp]
        ldar xzr, [x0]
        ldar x1, [x2+0]
        stlr x1, [x2]
        stlr w1, [x2]
        stlr x30, [sp]
        stlr xzr, [x0]
        stlr x1, [x2+0]
        ldarb w1, [x2]
        ldarb w30, [sp]
        stlrb w1, [x2]
        stlrb w30, [sp]
        ldarh w1, [x2]
        ldarh w30, [sp]
        stlrh w1, [x2]
        stlrh w30, [sp]
    }
#endif
    return 0;
}
