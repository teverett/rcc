// ARM bic (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE3C21000 0xE3C210FF 0xE3C21FFF 0xE3C214FF 0xE3C212FF 0xE3C21F41
// EXPECT_WORDS: 0xE3C21102 0xE3D21001 0xE1C21003 0xE1CDC00E 0xE1D21003 0xE1C21083
// EXPECT_WORDS: 0xE1C21F83 0xE1C210A3 0xE1C21023 0xE1C210C3 0xE1C21043 0xE1C210E3
// EXPECT_WORDS: 0xE1C21FE3 0xE1C21063 0xE1C21413 0xE1C21433 0xE1C21453 0xE1C21473
// EXPECT_WORDS: 0xE1D21413 0xE1C11002 0xE3C11004
int main() {
#if defined(__ARMV7A__)
    asm {
        bic r1, r2, 0
        bic r1, r2, 255
        bic r1, r2, 0x3fc
        bic r1, r2, 0xff000000
        bic r1, r2, 0xf000000f
        bic r1, r2, 0x104
        bic r1, r2, 0x80000000
        bics r1, r2, 1
        bic r1, r2, r3
        bic r12, sp, lr
        bics r1, r2, r3
        bic r1, r2, r3, lsl 1
        bic r1, r2, r3, lsl 31
        bic r1, r2, r3, lsr 1
        bic r1, r2, r3, lsr 32
        bic r1, r2, r3, asr 1
        bic r1, r2, r3, asr 32
        bic r1, r2, r3, ror 1
        bic r1, r2, r3, ror 31
        bic r1, r2, r3, rrx
        bic r1, r2, r3, lsl r4
        bic r1, r2, r3, lsr r4
        bic r1, r2, r3, asr r4
        bic r1, r2, r3, ror r4
        bics r1, r2, r3, lsl r4
        bic r1, r2
        bic r1, 4
    }
#endif
    return 0;
}
