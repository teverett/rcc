// ARM sbc (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2C21000 0xE2C210FF 0xE2C21FFF 0xE2C214FF 0xE2C212FF 0xE2C21F41
// EXPECT_WORDS: 0xE2C21102 0xE2D21001 0xE0C21003 0xE0CDC00E 0xE0D21003 0xE0C21083
// EXPECT_WORDS: 0xE0C21F83 0xE0C210A3 0xE0C21023 0xE0C210C3 0xE0C21043 0xE0C210E3
// EXPECT_WORDS: 0xE0C21FE3 0xE0C21063 0xE0C21413 0xE0C21433 0xE0C21453 0xE0C21473
// EXPECT_WORDS: 0xE0D21413 0xE0C11002 0xE2C11004
int main() {
#if defined(__ARMV7A__)
    asm {
        sbc r1, r2, 0
        sbc r1, r2, 255
        sbc r1, r2, 0x3fc
        sbc r1, r2, 0xff000000
        sbc r1, r2, 0xf000000f
        sbc r1, r2, 0x104
        sbc r1, r2, 0x80000000
        sbcs r1, r2, 1
        sbc r1, r2, r3
        sbc r12, sp, lr
        sbcs r1, r2, r3
        sbc r1, r2, r3, lsl 1
        sbc r1, r2, r3, lsl 31
        sbc r1, r2, r3, lsr 1
        sbc r1, r2, r3, lsr 32
        sbc r1, r2, r3, asr 1
        sbc r1, r2, r3, asr 32
        sbc r1, r2, r3, ror 1
        sbc r1, r2, r3, ror 31
        sbc r1, r2, r3, rrx
        sbc r1, r2, r3, lsl r4
        sbc r1, r2, r3, lsr r4
        sbc r1, r2, r3, asr r4
        sbc r1, r2, r3, ror r4
        sbcs r1, r2, r3, lsl r4
        sbc r1, r2
        sbc r1, 4
    }
#endif
    return 0;
}
