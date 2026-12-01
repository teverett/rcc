// AArch64 hints.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD503201F 0xD503203F 0xD503205F 0xD503207F 0xD503209F 0xD50320BF
// EXPECT_WORDS: 0xD503201F 0xD50320DF 0xD503211F 0xD50323FF 0xD503281F 0xD5032FFF
int main() {
#if defined(__aarch64__)
    asm {
        nop
        yield
        wfe
        wfi
        sev
        sevl
        hint 0
        hint 6
        hint 8
        hint 31
        hint 64
        hint 127
    }
#endif
    return 0;
}
