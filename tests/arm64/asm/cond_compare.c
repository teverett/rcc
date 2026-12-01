// AArch64 ccmp/ccmn.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xFA420024 0xFA5F082F 0xFA421024 0xFA5F182F 0xFA42A024 0xFA5FA82F
// EXPECT_WORDS: 0xFA42B024 0xFA5FB82F 0xFA42E024 0xFA5FE82F 0xFA42F024 0xFA5FF82F
// EXPECT_WORDS: 0x7A428020 0x7A409828 0xBA420024 0xBA5F082F 0xBA421024 0xBA5F182F
// EXPECT_WORDS: 0xBA42A024 0xBA5FA82F 0xBA42B024 0xBA5FB82F 0xBA42E024 0xBA5FE82F
// EXPECT_WORDS: 0xBA42F024 0xBA5FF82F 0x3A428020 0x3A409828
int main() {
#if defined(__aarch64__)
    asm {
        ccmp x1, x2, 4, eq
        ccmp x1, 31, 15, eq
        ccmp x1, x2, 4, ne
        ccmp x1, 31, 15, ne
        ccmp x1, x2, 4, ge
        ccmp x1, 31, 15, ge
        ccmp x1, x2, 4, lt
        ccmp x1, 31, 15, lt
        ccmp x1, x2, 4, al
        ccmp x1, 31, 15, al
        ccmp x1, x2, 4, nv
        ccmp x1, 31, 15, nv
        ccmp w1, w2, 0, hi
        ccmp w1, 0, 8, ls
        ccmn x1, x2, 4, eq
        ccmn x1, 31, 15, eq
        ccmn x1, x2, 4, ne
        ccmn x1, 31, 15, ne
        ccmn x1, x2, 4, ge
        ccmn x1, 31, 15, ge
        ccmn x1, x2, 4, lt
        ccmn x1, 31, 15, lt
        ccmn x1, x2, 4, al
        ccmn x1, 31, 15, al
        ccmn x1, x2, 4, nv
        ccmn x1, 31, 15, nv
        ccmn w1, w2, 0, hi
        ccmn w1, 0, 8, ls
    }
#endif
    return 0;
}
