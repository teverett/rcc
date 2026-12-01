// ARM and (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2021000 0xE20210FF 0xE2021FFF 0xE20214FF 0xE20212FF 0xE2021F41
// EXPECT_WORDS: 0xE2021102 0xE2121001 0xE0021003 0xE00DC00E 0xE0121003 0xE0021083
// EXPECT_WORDS: 0xE0021F83 0xE00210A3 0xE0021023 0xE00210C3 0xE0021043 0xE00210E3
// EXPECT_WORDS: 0xE0021FE3 0xE0021063 0xE0021413 0xE0021433 0xE0021453 0xE0021473
// EXPECT_WORDS: 0xE0121413 0xE0011002 0xE2011004
int main() {
#if defined(__ARMV7A__)
    asm {
        and r1, r2, 0
        and r1, r2, 255
        and r1, r2, 0x3fc
        and r1, r2, 0xff000000
        and r1, r2, 0xf000000f
        and r1, r2, 0x104
        and r1, r2, 0x80000000
        ands r1, r2, 1
        and r1, r2, r3
        and r12, sp, lr
        ands r1, r2, r3
        and r1, r2, r3, lsl 1
        and r1, r2, r3, lsl 31
        and r1, r2, r3, lsr 1
        and r1, r2, r3, lsr 32
        and r1, r2, r3, asr 1
        and r1, r2, r3, asr 32
        and r1, r2, r3, ror 1
        and r1, r2, r3, ror 31
        and r1, r2, r3, rrx
        and r1, r2, r3, lsl r4
        and r1, r2, r3, lsr r4
        and r1, r2, r3, asr r4
        and r1, r2, r3, ror r4
        ands r1, r2, r3, lsl r4
        and r1, r2
        and r1, 4
    }
#endif
    return 0;
}
