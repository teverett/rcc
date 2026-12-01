// ARM mvn.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE3E01000 0xE3E010FF 0xE3E01FFF 0xE3E014FF 0xE3E012FF 0xE3E01F41
// EXPECT_WORDS: 0xE3E01102 0xE3F01001 0xE1E01003 0xE1E0F00E 0xE1F01003 0xE1E01083
// EXPECT_WORDS: 0xE1E01F83 0xE1E010A3 0xE1E01023 0xE1E010C3 0xE1E01043 0xE1E010E3
// EXPECT_WORDS: 0xE1E01FE3 0xE1E01063 0xE1E01413 0xE1E01433 0xE1E01453 0xE1E01473
// EXPECT_WORDS: 0xE1F01473
int main() {
#if defined(__ARMV7A__)
    asm {
        mvn r1, 0
        mvn r1, 255
        mvn r1, 0x3fc
        mvn r1, 0xff000000
        mvn r1, 0xf000000f
        mvn r1, 0x104
        mvn r1, 0x80000000
        mvns r1, 1
        mvn r1, r3
        mvn pc, lr
        mvns r1, r3
        mvn r1, r3, lsl 1
        mvn r1, r3, lsl 31
        mvn r1, r3, lsr 1
        mvn r1, r3, lsr 32
        mvn r1, r3, asr 1
        mvn r1, r3, asr 32
        mvn r1, r3, ror 1
        mvn r1, r3, ror 31
        mvn r1, r3, rrx
        mvn r1, r3, lsl r4
        mvn r1, r3, lsr r4
        mvn r1, r3, asr r4
        mvn r1, r3, ror r4
        mvns r1, r3, ror r4
    }
#endif
    return 0;
}
