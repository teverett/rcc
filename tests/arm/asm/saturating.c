// ARM saturating add/subtract (qadd/qsub/qdadd/qdsub).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE1031052 0xE10CA05B 0xE1231052 0xE12CA05B 0xE1431052 0xE14CA05B
// EXPECT_WORDS: 0xE1631052 0xE16CA05B
int main() {
#if defined(__ARMV7A__)
    asm {
        qadd r1, r2, r3
        qadd r10, r11, r12
        qsub r1, r2, r3
        qsub r10, r11, r12
        qdadd r1, r2, r3
        qdadd r10, r11, r12
        qdsub r1, r2, r3
        qdsub r10, r11, r12
    }
#endif
    return 0;
}
