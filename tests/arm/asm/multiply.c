// ARM multiply and long multiply.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE0010392 0xE0110392 0xE0010291 0xE0214392 0xE0314392 0xE0614392
// EXPECT_WORDS: 0xE0421493 0xE0821493 0xE0965897 0xE0A21493 0xE0B65897 0xE0C21493
// EXPECT_WORDS: 0xE0D65897 0xE0E21493 0xE0F65897
int main() {
#if defined(__ARMV7A__)
    asm {
        mul r1, r2, r3
        muls r1, r2, r3
        mul r1, r2
        mla r1, r2, r3, r4
        mlas r1, r2, r3, r4
        mls r1, r2, r3, r4
        umaal r1, r2, r3, r4
        umull r1, r2, r3, r4
        umulls r5, r6, r7, r8
        umlal r1, r2, r3, r4
        umlals r5, r6, r7, r8
        smull r1, r2, r3, r4
        smulls r5, r6, r7, r8
        smlal r1, r2, r3, r4
        smlals r5, r6, r7, r8
    }
#endif
    return 0;
}
