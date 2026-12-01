// ARM sub (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2421000 0xE24210FF 0xE2421FFF 0xE24214FF 0xE24212FF 0xE2421F41
// EXPECT_WORDS: 0xE2421102 0xE2521001 0xE0421003 0xE04DC00E 0xE0521003 0xE0421083
// EXPECT_WORDS: 0xE0421F83 0xE04210A3 0xE0421023 0xE04210C3 0xE0421043 0xE04210E3
// EXPECT_WORDS: 0xE0421FE3 0xE0421063 0xE0421413 0xE0421433 0xE0421453 0xE0421473
// EXPECT_WORDS: 0xE0521413 0xE0411002 0xE2411004
int main() {
#if defined(__ARMV7A__)
    asm {
        sub r1, r2, 0
        sub r1, r2, 255
        sub r1, r2, 0x3fc
        sub r1, r2, 0xff000000
        sub r1, r2, 0xf000000f
        sub r1, r2, 0x104
        sub r1, r2, 0x80000000
        subs r1, r2, 1
        sub r1, r2, r3
        sub r12, sp, lr
        subs r1, r2, r3
        sub r1, r2, r3, lsl 1
        sub r1, r2, r3, lsl 31
        sub r1, r2, r3, lsr 1
        sub r1, r2, r3, lsr 32
        sub r1, r2, r3, asr 1
        sub r1, r2, r3, asr 32
        sub r1, r2, r3, ror 1
        sub r1, r2, r3, ror 31
        sub r1, r2, r3, rrx
        sub r1, r2, r3, lsl r4
        sub r1, r2, r3, lsr r4
        sub r1, r2, r3, asr r4
        sub r1, r2, r3, ror r4
        subs r1, r2, r3, lsl r4
        sub r1, r2
        sub r1, 4
    }
#endif
    return 0;
}
