// ARM bitfield extract/clear/insert.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE7A01052 0xE7A411D2 0xE7BF1052 0xE7A01FD2 0xE7AF1852 0xE7E01052
// EXPECT_WORDS: 0xE7E411D2 0xE7FF1052 0xE7E01FD2 0xE7EF1852 0xE7C0101F 0xE7C01012
// EXPECT_WORDS: 0xE7CB121F 0xE7CB1212 0xE7DF101F 0xE7DF1012 0xE7DF1F9F 0xE7DF1F92
int main() {
#if defined(__ARMV7A__)
    asm {
        sbfx r1, r2, 0, 1
        sbfx r1, r2, 3, 5
        sbfx r1, r2, 0, 32
        sbfx r1, r2, 31, 1
        sbfx r1, r2, 16, 16
        ubfx r1, r2, 0, 1
        ubfx r1, r2, 3, 5
        ubfx r1, r2, 0, 32
        ubfx r1, r2, 31, 1
        ubfx r1, r2, 16, 16
        bfc r1, 0, 1
        bfi r1, r2, 0, 1
        bfc r1, 4, 8
        bfi r1, r2, 4, 8
        bfc r1, 0, 32
        bfi r1, r2, 0, 32
        bfc r1, 31, 1
        bfi r1, r2, 31, 1
    }
#endif
    return 0;
}
