// ARM doubleword loads and stores (ldrd/strd).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE1C240D0 0xE1C24FDF 0xE1424FDF 0xE18240D3 0xE10240D3 0xE1E240D8
// EXPECT_WORDS: 0xE12240D3 0xE0C240D8 0xE04240D8 0xE08240D3 0xE00240D3 0xE1C240F0
// EXPECT_WORDS: 0xE1C24FFF 0xE1424FFF 0xE18240F3 0xE10240F3 0xE1E240F8 0xE12240F3
// EXPECT_WORDS: 0xE0C240F8 0xE04240F8 0xE08240F3 0xE00240F3 0xE1CF20D0 0xE320F000
// EXPECT_WORDS: 0xE320F000 0xE14F20DC
int main() {
#if defined(__ARMV7A__)
    asm {
        ldrd r4, r5, [r2]
        ldrd r4, r5, [r2+255]
        ldrd r4, r5, [r2-255]
        ldrd r4, r5, [r2+r3]
        ldrd r4, r5, [r2-r3]
        ldrd r4, r5, wb [r2+8]
        ldrd r4, r5, wb [r2-r3]
        ldrd r4, r5, [r2], 8
        ldrd r4, r5, [r2], -8
        ldrd r4, r5, [r2], r3
        ldrd r4, r5, [r2], -r3
        strd r4, r5, [r2]
        strd r4, r5, [r2+255]
        strd r4, r5, [r2-255]
        strd r4, r5, [r2+r3]
        strd r4, r5, [r2-r3]
        strd r4, r5, wb [r2+8]
        strd r4, r5, wb [r2-r3]
        strd r4, r5, [r2], 8
        strd r4, r5, [r2], -8
        strd r4, r5, [r2], r3
        strd r4, r5, [r2], -r3
        ldrd r2, r3, L22
        nop
        L22:
        L23:
        nop
        ldrd r2, r3, L23
    }
#endif
    return 0;
}
