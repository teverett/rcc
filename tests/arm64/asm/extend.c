// AArch64 sign/zero-extend aliases.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x93401C41 0x93403C41 0x13001C41 0x13003C41 0x93407C41 0x93407FFE
// EXPECT_WORDS: 0x53001C41 0x53003C41
int main() {
#if defined(__aarch64__)
    asm {
        sxtb x1, w2
        sxth x1, w2
        sxtb w1, w2
        sxth w1, w2
        sxtw x1, w2
        sxtw x30, wzr
        uxtb w1, w2
        uxth w1, w2
    }
#endif
    return 0;
}
