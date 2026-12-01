// ARM orr (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE3821000 0xE38210FF 0xE3821FFF 0xE38214FF 0xE38212FF 0xE3821F41
// EXPECT_WORDS: 0xE3821102 0xE3921001 0xE1821003 0xE18DC00E 0xE1921003 0xE1821083
// EXPECT_WORDS: 0xE1821F83 0xE18210A3 0xE1821023 0xE18210C3 0xE1821043 0xE18210E3
// EXPECT_WORDS: 0xE1821FE3 0xE1821063 0xE1821413 0xE1821433 0xE1821453 0xE1821473
// EXPECT_WORDS: 0xE1921413 0xE1811002 0xE3811004
int main() {
#if defined(__ARMV7A__)
    asm {
        orr r1, r2, 0
        orr r1, r2, 255
        orr r1, r2, 0x3fc
        orr r1, r2, 0xff000000
        orr r1, r2, 0xf000000f
        orr r1, r2, 0x104
        orr r1, r2, 0x80000000
        orrs r1, r2, 1
        orr r1, r2, r3
        orr r12, sp, lr
        orrs r1, r2, r3
        orr r1, r2, r3, lsl 1
        orr r1, r2, r3, lsl 31
        orr r1, r2, r3, lsr 1
        orr r1, r2, r3, lsr 32
        orr r1, r2, r3, asr 1
        orr r1, r2, r3, asr 32
        orr r1, r2, r3, ror 1
        orr r1, r2, r3, ror 31
        orr r1, r2, r3, rrx
        orr r1, r2, r3, lsl r4
        orr r1, r2, r3, lsr r4
        orr r1, r2, r3, asr r4
        orr r1, r2, r3, ror r4
        orrs r1, r2, r3, lsl r4
        orr r1, r2
        orr r1, 4
    }
#endif
    return 0;
}
