// ARM parallel add/subtract and sel.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE6121F13 0xE6121F33 0xE6121F53 0xE6121F73 0xE6121F93 0xE6121FF3
// EXPECT_WORDS: 0xE6221F13 0xE6221F33 0xE6221F53 0xE6221F73 0xE6221F93 0xE6221FF3
// EXPECT_WORDS: 0xE6321F13 0xE6321F33 0xE6321F53 0xE6321F73 0xE6321F93 0xE6321FF3
// EXPECT_WORDS: 0xE6521F13 0xE6521F33 0xE6521F53 0xE6521F73 0xE6521F93 0xE6521FF3
// EXPECT_WORDS: 0xE6621F13 0xE6621F33 0xE6621F53 0xE6621F73 0xE6621F93 0xE6621FF3
// EXPECT_WORDS: 0xE6721F13 0xE6721F33 0xE6721F53 0xE6721F73 0xE6721F93 0xE6721FF3
// EXPECT_WORDS: 0xE6821FB3
int main() {
#if defined(__ARMV7A__)
    asm {
        sadd16 r1, r2, r3
        sasx r1, r2, r3
        ssax r1, r2, r3
        ssub16 r1, r2, r3
        sadd8 r1, r2, r3
        ssub8 r1, r2, r3
        qadd16 r1, r2, r3
        qasx r1, r2, r3
        qsax r1, r2, r3
        qsub16 r1, r2, r3
        qadd8 r1, r2, r3
        qsub8 r1, r2, r3
        shadd16 r1, r2, r3
        shasx r1, r2, r3
        shsax r1, r2, r3
        shsub16 r1, r2, r3
        shadd8 r1, r2, r3
        shsub8 r1, r2, r3
        uadd16 r1, r2, r3
        uasx r1, r2, r3
        usax r1, r2, r3
        usub16 r1, r2, r3
        uadd8 r1, r2, r3
        usub8 r1, r2, r3
        uqadd16 r1, r2, r3
        uqasx r1, r2, r3
        uqsax r1, r2, r3
        uqsub16 r1, r2, r3
        uqadd8 r1, r2, r3
        uqsub8 r1, r2, r3
        uhadd16 r1, r2, r3
        uhasx r1, r2, r3
        uhsax r1, r2, r3
        uhsub16 r1, r2, r3
        uhadd8 r1, r2, r3
        uhsub8 r1, r2, r3
        sel r1, r2, r3
    }
#endif
    return 0;
}
