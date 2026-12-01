// ARM rsb (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2621000 0xE26210FF 0xE2621FFF 0xE26214FF 0xE26212FF 0xE2621F41
// EXPECT_WORDS: 0xE2621102 0xE2721001 0xE0621003 0xE06DC00E 0xE0721003 0xE0621083
// EXPECT_WORDS: 0xE0621F83 0xE06210A3 0xE0621023 0xE06210C3 0xE0621043 0xE06210E3
// EXPECT_WORDS: 0xE0621FE3 0xE0621063 0xE0621413 0xE0621433 0xE0621453 0xE0621473
// EXPECT_WORDS: 0xE0721413 0xE0611002 0xE2611004
int main() {
#if defined(__ARMV7A__)
    asm {
        rsb r1, r2, 0
        rsb r1, r2, 255
        rsb r1, r2, 0x3fc
        rsb r1, r2, 0xff000000
        rsb r1, r2, 0xf000000f
        rsb r1, r2, 0x104
        rsb r1, r2, 0x80000000
        rsbs r1, r2, 1
        rsb r1, r2, r3
        rsb r12, sp, lr
        rsbs r1, r2, r3
        rsb r1, r2, r3, lsl 1
        rsb r1, r2, r3, lsl 31
        rsb r1, r2, r3, lsr 1
        rsb r1, r2, r3, lsr 32
        rsb r1, r2, r3, asr 1
        rsb r1, r2, r3, asr 32
        rsb r1, r2, r3, ror 1
        rsb r1, r2, r3, ror 31
        rsb r1, r2, r3, rrx
        rsb r1, r2, r3, lsl r4
        rsb r1, r2, r3, lsr r4
        rsb r1, r2, r3, asr r4
        rsb r1, r2, r3, ror r4
        rsbs r1, r2, r3, lsl r4
        rsb r1, r2
        rsb r1, 4
    }
#endif
    return 0;
}
