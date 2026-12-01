// ARM rsc (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2E21000 0xE2E210FF 0xE2E21FFF 0xE2E214FF 0xE2E212FF 0xE2E21F41
// EXPECT_WORDS: 0xE2E21102 0xE2F21001 0xE0E21003 0xE0EDC00E 0xE0F21003 0xE0E21083
// EXPECT_WORDS: 0xE0E21F83 0xE0E210A3 0xE0E21023 0xE0E210C3 0xE0E21043 0xE0E210E3
// EXPECT_WORDS: 0xE0E21FE3 0xE0E21063 0xE0E21413 0xE0E21433 0xE0E21453 0xE0E21473
// EXPECT_WORDS: 0xE0F21413 0xE0E11002 0xE2E11004
int main() {
#if defined(__ARMV7A__)
    asm {
        rsc r1, r2, 0
        rsc r1, r2, 255
        rsc r1, r2, 0x3fc
        rsc r1, r2, 0xff000000
        rsc r1, r2, 0xf000000f
        rsc r1, r2, 0x104
        rsc r1, r2, 0x80000000
        rscs r1, r2, 1
        rsc r1, r2, r3
        rsc r12, sp, lr
        rscs r1, r2, r3
        rsc r1, r2, r3, lsl 1
        rsc r1, r2, r3, lsl 31
        rsc r1, r2, r3, lsr 1
        rsc r1, r2, r3, lsr 32
        rsc r1, r2, r3, asr 1
        rsc r1, r2, r3, asr 32
        rsc r1, r2, r3, ror 1
        rsc r1, r2, r3, ror 31
        rsc r1, r2, r3, rrx
        rsc r1, r2, r3, lsl r4
        rsc r1, r2, r3, lsr r4
        rsc r1, r2, r3, asr r4
        rsc r1, r2, r3, ror r4
        rscs r1, r2, r3, lsl r4
        rsc r1, r2
        rsc r1, 4
    }
#endif
    return 0;
}
