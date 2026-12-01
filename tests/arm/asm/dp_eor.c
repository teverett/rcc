// ARM eor (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2221000 0xE22210FF 0xE2221FFF 0xE22214FF 0xE22212FF 0xE2221F41
// EXPECT_WORDS: 0xE2221102 0xE2321001 0xE0221003 0xE02DC00E 0xE0321003 0xE0221083
// EXPECT_WORDS: 0xE0221F83 0xE02210A3 0xE0221023 0xE02210C3 0xE0221043 0xE02210E3
// EXPECT_WORDS: 0xE0221FE3 0xE0221063 0xE0221413 0xE0221433 0xE0221453 0xE0221473
// EXPECT_WORDS: 0xE0321413 0xE0211002 0xE2211004
int main() {
#if defined(__ARMV7A__)
    asm {
        eor r1, r2, 0
        eor r1, r2, 255
        eor r1, r2, 0x3fc
        eor r1, r2, 0xff000000
        eor r1, r2, 0xf000000f
        eor r1, r2, 0x104
        eor r1, r2, 0x80000000
        eors r1, r2, 1
        eor r1, r2, r3
        eor r12, sp, lr
        eors r1, r2, r3
        eor r1, r2, r3, lsl 1
        eor r1, r2, r3, lsl 31
        eor r1, r2, r3, lsr 1
        eor r1, r2, r3, lsr 32
        eor r1, r2, r3, asr 1
        eor r1, r2, r3, asr 32
        eor r1, r2, r3, ror 1
        eor r1, r2, r3, ror 31
        eor r1, r2, r3, rrx
        eor r1, r2, r3, lsl r4
        eor r1, r2, r3, lsr r4
        eor r1, r2, r3, asr r4
        eor r1, r2, r3, ror r4
        eors r1, r2, r3, lsl r4
        eor r1, r2
        eor r1, 4
    }
#endif
    return 0;
}
