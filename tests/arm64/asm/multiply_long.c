// AArch64 long and high multiplies.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x9B231041 0x9B207FFE 0x9B239041 0x9B20FFFE 0x9BA31041 0x9BA07FFE
// EXPECT_WORDS: 0x9BA39041 0x9BA0FFFE 0x9B237C41 0x9B207FFE 0x9B23FC41 0x9B20FFFE
// EXPECT_WORDS: 0x9BA37C41 0x9BA07FFE 0x9BA3FC41 0x9BA0FFFE 0x9B437C41 0x9B407FFE
// EXPECT_WORDS: 0x9BC37C41 0x9BC07FFE
int main() {
#if defined(__aarch64__)
    asm {
        smaddl x1, w2, w3, x4
        smaddl x30, wzr, w0, xzr
        smsubl x1, w2, w3, x4
        smsubl x30, wzr, w0, xzr
        umaddl x1, w2, w3, x4
        umaddl x30, wzr, w0, xzr
        umsubl x1, w2, w3, x4
        umsubl x30, wzr, w0, xzr
        smull x1, w2, w3
        smull x30, wzr, w0
        smnegl x1, w2, w3
        smnegl x30, wzr, w0
        umull x1, w2, w3
        umull x30, wzr, w0
        umnegl x1, w2, w3
        umnegl x30, wzr, w0
        smulh x1, x2, x3
        smulh x30, xzr, x0
        umulh x1, x2, x3
        umulh x30, xzr, x0
    }
#endif
    return 0;
}
