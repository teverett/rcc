// ARM mov, including the MOVW fallback for a 16-bit constant.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE3A01000 0xE3A010FF 0xE3A01FFF 0xE3A014FF 0xE3A012FF 0xE3A01F41
// EXPECT_WORDS: 0xE3A01102 0xE3B01001 0xE1A01003 0xE1A0F00E 0xE1B01003 0xE1A01083
// EXPECT_WORDS: 0xE1A01F83 0xE1A010A3 0xE1A01023 0xE1A010C3 0xE1A01043 0xE1A010E3
// EXPECT_WORDS: 0xE1A01FE3 0xE1A01063 0xE1A01413 0xE1A01433 0xE1A01453 0xE1A01473
// EXPECT_WORDS: 0xE1B01473 0xE3011234 0xE30F1FFF
int main() {
#if defined(__ARMV7A__)
    asm {
        mov r1, 0
        mov r1, 255
        mov r1, 0x3fc
        mov r1, 0xff000000
        mov r1, 0xf000000f
        mov r1, 0x104
        mov r1, 0x80000000
        movs r1, 1
        mov r1, r3
        mov pc, lr
        movs r1, r3
        mov r1, r3, lsl 1
        mov r1, r3, lsl 31
        mov r1, r3, lsr 1
        mov r1, r3, lsr 32
        mov r1, r3, asr 1
        mov r1, r3, asr 32
        mov r1, r3, ror 1
        mov r1, r3, ror 31
        mov r1, r3, rrx
        mov r1, r3, lsl r4
        mov r1, r3, lsr r4
        mov r1, r3, asr r4
        mov r1, r3, ror r4
        movs r1, r3, ror r4
        mov r1, 0x1234
        mov r1, 0xffff
    }
#endif
    return 0;
}
