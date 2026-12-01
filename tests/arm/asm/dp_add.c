// ARM add (data processing, every operand2 form).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE2821000 0xE28210FF 0xE2821FFF 0xE28214FF 0xE28212FF 0xE2821F41
// EXPECT_WORDS: 0xE2821102 0xE2921001 0xE0821003 0xE08DC00E 0xE0921003 0xE0821083
// EXPECT_WORDS: 0xE0821F83 0xE08210A3 0xE0821023 0xE08210C3 0xE0821043 0xE08210E3
// EXPECT_WORDS: 0xE0821FE3 0xE0821063 0xE0821413 0xE0821433 0xE0821453 0xE0821473
// EXPECT_WORDS: 0xE0921413 0xE0811002 0xE2811004
int main() {
#if defined(__ARMV7A__)
    asm {
        add r1, r2, 0
        add r1, r2, 255
        add r1, r2, 0x3fc
        add r1, r2, 0xff000000
        add r1, r2, 0xf000000f
        add r1, r2, 0x104
        add r1, r2, 0x80000000
        adds r1, r2, 1
        add r1, r2, r3
        add r12, sp, lr
        adds r1, r2, r3
        add r1, r2, r3, lsl 1
        add r1, r2, r3, lsl 31
        add r1, r2, r3, lsr 1
        add r1, r2, r3, lsr 32
        add r1, r2, r3, asr 1
        add r1, r2, r3, asr 32
        add r1, r2, r3, ror 1
        add r1, r2, r3, ror 31
        add r1, r2, r3, rrx
        add r1, r2, r3, lsl r4
        add r1, r2, r3, lsr r4
        add r1, r2, r3, asr r4
        add r1, r2, r3, ror r4
        adds r1, r2, r3, lsl r4
        add r1, r2
        add r1, 4
    }
#endif
    return 0;
}
