// AArch64 udiv/sdiv.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x9AC30841 0x1AC30841 0x9AC00BFE 0x9AC30C41 0x1AC30C41 0x9AC00FFE
int main() {
#if defined(__aarch64__)
    asm {
        udiv x1, x2, x3
        udiv w1, w2, w3
        udiv x30, xzr, x0
        sdiv x1, x2, x3
        sdiv w1, w2, w3
        sdiv x30, xzr, x0
    }
#endif
    return 0;
}
