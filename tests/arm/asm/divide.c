// ARM integer divide (sdiv/udiv).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE711F312 0xE710FE1C 0xE731F312 0xE730FE1C
int main() {
#if defined(__ARMV7A__)
    asm {
        sdiv r1, r2, r3
        sdiv r0, r12, lr
        udiv r1, r2, r3
        udiv r0, r12, lr
    }
#endif
    return 0;
}
