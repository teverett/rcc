// AArch64 sbfm/bfm/ubfm.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x93400041 0x9340FC41 0x937FFC41 0x93411C41 0x93607C41 0x93483C41
// EXPECT_WORDS: 0x937C0C41 0x13007C41 0x131F7C41 0x13011C41 0x13181C41 0x13103C41
// EXPECT_WORDS: 0xB3400041 0xB340FC41 0xB37FFC41 0xB3411C41 0xB3607C41 0xB3483C41
// EXPECT_WORDS: 0xB37C0C41 0x33007C41 0x331F7C41 0x33011C41 0x33181C41 0x33103C41
// EXPECT_WORDS: 0xD3400041 0xD340FC41 0xD37FFC41 0xD3411C41 0xD3607C41 0xD3483C41
// EXPECT_WORDS: 0xD37C0C41 0x53007C41 0x531F7C41 0x53011C41 0x53181C41 0x53103C41
int main() {
#if defined(__aarch64__)
    asm {
        sbfm x1, x2, 0, 0
        sbfm x1, x2, 0, 63
        sbfm x1, x2, 63, 63
        sbfm x1, x2, 1, 7
        sbfm x1, x2, 32, 31
        sbfm x1, x2, 8, 15
        sbfm x1, x2, 60, 3
        sbfm w1, w2, 0, 31
        sbfm w1, w2, 31, 31
        sbfm w1, w2, 1, 7
        sbfm w1, w2, 24, 7
        sbfm w1, w2, 16, 15
        bfm x1, x2, 0, 0
        bfm x1, x2, 0, 63
        bfm x1, x2, 63, 63
        bfm x1, x2, 1, 7
        bfm x1, x2, 32, 31
        bfm x1, x2, 8, 15
        bfm x1, x2, 60, 3
        bfm w1, w2, 0, 31
        bfm w1, w2, 31, 31
        bfm w1, w2, 1, 7
        bfm w1, w2, 24, 7
        bfm w1, w2, 16, 15
        ubfm x1, x2, 0, 0
        ubfm x1, x2, 0, 63
        ubfm x1, x2, 63, 63
        ubfm x1, x2, 1, 7
        ubfm x1, x2, 32, 31
        ubfm x1, x2, 8, 15
        ubfm x1, x2, 60, 3
        ubfm w1, w2, 0, 31
        ubfm w1, w2, 31, 31
        ubfm w1, w2, 1, 7
        ubfm w1, w2, 24, 7
        ubfm w1, w2, 16, 15
    }
#endif
    return 0;
}
