// AArch64 bitfield extract/insert aliases.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x93400041 0x9340FC41 0x93442C41 0x937FFC41 0x9360FC41 0x13007C41
// EXPECT_WORDS: 0x13031C41 0x131F7C41 0xD3400041 0xD340FC41 0xD3442C41 0xD37FFC41
// EXPECT_WORDS: 0xD360FC41 0x53007C41 0x53031C41 0x531F7C41 0xB3400041 0xB340FC41
// EXPECT_WORDS: 0xB3442C41 0xB37FFC41 0xB360FC41 0x33007C41 0x33031C41 0x331F7C41
// EXPECT_WORDS: 0x937F0041 0x937FF841 0x937C1C41 0x93410041 0x93607C41 0x131F7841
// EXPECT_WORDS: 0x131D1041 0x13010041 0xD37F0041 0xD37FF841 0xD37C1C41 0xD3410041
// EXPECT_WORDS: 0xD3607C41 0x531F7841 0x531D1041 0x53010041 0xB37F0041 0xB37FF841
// EXPECT_WORDS: 0xB37C1C41 0xB3410041 0xB3607C41 0x331F7841 0x331D1041 0x33010041
int main() {
#if defined(__aarch64__)
    asm {
        sbfx x1, x2, 0, 1
        sbfx x1, x2, 0, 64
        sbfx x1, x2, 4, 8
        sbfx x1, x2, 63, 1
        sbfx x1, x2, 32, 32
        sbfx w1, w2, 0, 32
        sbfx w1, w2, 3, 5
        sbfx w1, w2, 31, 1
        ubfx x1, x2, 0, 1
        ubfx x1, x2, 0, 64
        ubfx x1, x2, 4, 8
        ubfx x1, x2, 63, 1
        ubfx x1, x2, 32, 32
        ubfx w1, w2, 0, 32
        ubfx w1, w2, 3, 5
        ubfx w1, w2, 31, 1
        bfxil x1, x2, 0, 1
        bfxil x1, x2, 0, 64
        bfxil x1, x2, 4, 8
        bfxil x1, x2, 63, 1
        bfxil x1, x2, 32, 32
        bfxil w1, w2, 0, 32
        bfxil w1, w2, 3, 5
        bfxil w1, w2, 31, 1
        sbfiz x1, x2, 1, 1
        sbfiz x1, x2, 1, 63
        sbfiz x1, x2, 4, 8
        sbfiz x1, x2, 63, 1
        sbfiz x1, x2, 32, 32
        sbfiz w1, w2, 1, 31
        sbfiz w1, w2, 3, 5
        sbfiz w1, w2, 31, 1
        ubfiz x1, x2, 1, 1
        ubfiz x1, x2, 1, 63
        ubfiz x1, x2, 4, 8
        ubfiz x1, x2, 63, 1
        ubfiz x1, x2, 32, 32
        ubfiz w1, w2, 1, 31
        ubfiz w1, w2, 3, 5
        ubfiz w1, w2, 31, 1
        bfi x1, x2, 1, 1
        bfi x1, x2, 1, 63
        bfi x1, x2, 4, 8
        bfi x1, x2, 63, 1
        bfi x1, x2, 32, 32
        bfi w1, w2, 1, 31
        bfi w1, w2, 3, 5
        bfi w1, w2, 31, 1
    }
#endif
    return 0;
}
