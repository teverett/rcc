// AArch64 crc32 and crc32c.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x1AC34041 0x1AC043FE 0x1AC34441 0x1AC047FE 0x1AC34841 0x1AC04BFE
// EXPECT_WORDS: 0x1AC35041 0x1AC053FE 0x1AC35441 0x1AC057FE 0x1AC35841 0x1AC05BFE
// EXPECT_WORDS: 0x9AC34C41 0x9AC04FFE 0x9AC35C41 0x9AC05FFE
int main() {
#if defined(__aarch64__)
    asm {
        crc32b w1, w2, w3
        crc32b w30, wzr, w0
        crc32h w1, w2, w3
        crc32h w30, wzr, w0
        crc32w w1, w2, w3
        crc32w w30, wzr, w0
        crc32cb w1, w2, w3
        crc32cb w30, wzr, w0
        crc32ch w1, w2, w3
        crc32ch w30, wzr, w0
        crc32cw w1, w2, w3
        crc32cw w30, wzr, w0
        crc32x w1, w2, x3
        crc32x w30, wzr, x0
        crc32cx w1, w2, x3
        crc32cx w30, wzr, x0
    }
#endif
    return 0;
}
