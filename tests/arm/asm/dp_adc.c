// ARM adc (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2A21000 0xE2A210FF 0xE2A21FFF 0xE2A214FF 0xE2A212FF 0xE2A21F41
// EXPECT_WORDS: 0xE2A21102 0xE2B21001 0xE0A21003 0xE0ADC00E 0xE0B21003 0xE0A21083
// EXPECT_WORDS: 0xE0A21F83 0xE0A210A3 0xE0A21023 0xE0A210C3 0xE0A21043 0xE0A210E3
// EXPECT_WORDS: 0xE0A21FE3 0xE0A21063 0xE0A21413 0xE0A21433 0xE0A21453 0xE0A21473
// EXPECT_WORDS: 0xE0B21413 0xE0A11002 0xE2A11004
int main() {
#if defined(__ARMV7A__)
    asm {
        adc r1, r2, 0
        adc r1, r2, 255
        adc r1, r2, 0x3fc
        adc r1, r2, 0xff000000
        adc r1, r2, 0xf000000f
        adc r1, r2, 0x104
        adc r1, r2, 0x80000000
        adcs r1, r2, 1
        adc r1, r2, r3
        adc r12, sp, lr
        adcs r1, r2, r3
        adc r1, r2, r3, lsl 1
        adc r1, r2, r3, lsl 31
        adc r1, r2, r3, lsr 1
        adc r1, r2, r3, lsr 32
        adc r1, r2, r3, asr 1
        adc r1, r2, r3, asr 32
        adc r1, r2, r3, ror 1
        adc r1, r2, r3, ror 31
        adc r1, r2, r3, rrx
        adc r1, r2, r3, lsl r4
        adc r1, r2, r3, lsr r4
        adc r1, r2, r3, asr r4
        adc r1, r2, r3, ror r4
        adcs r1, r2, r3, lsl r4
        adc r1, r2
        adc r1, 4
    }
#endif
    return 0;
}
