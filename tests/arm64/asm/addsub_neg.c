// AArch64 neg/negs aliases.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xCB0203E1 0x4B0203E1 0xCB0213E1 0xCB42FFE1 0x4B827FE1 0xCB0203FF
// EXPECT_WORDS: 0xEB0203E1 0x6B0203E1 0xEB0213E1 0xEB42FFE1 0x6B827FE1 0xEB0203FF
int main() {
#if defined(__aarch64__)
    asm {
        neg x1, x2
        neg w1, w2
        neg x1, x2, lsl 4
        neg x1, x2, lsr 63
        neg w1, w2, asr 31
        neg xzr, x2
        negs x1, x2
        negs w1, w2
        negs x1, x2, lsl 4
        negs x1, x2, lsr 63
        negs w1, w2, asr 31
        negs xzr, x2
    }
#endif
    return 0;
}
