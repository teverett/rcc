// ARM byte/bit reverse and count leading zeros.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE6BF1F32 0xE6BFCF3E 0xE6BF1FB2 0xE6BFCFBE 0xE6FF1FB2 0xE6FFCFBE
// EXPECT_WORDS: 0xE6FF1F32 0xE6FFCF3E 0xE16F1F12 0xE16FCF1E
int main() {
#if defined(__ARMV7A__)
    asm {
        rev r1, r2
        rev r12, lr
        rev16 r1, r2
        rev16 r12, lr
        revsh r1, r2
        revsh r12, lr
        rbit r1, r2
        rbit r12, lr
        clz r1, r2
        clz r12, lr
    }
#endif
    return 0;
}
