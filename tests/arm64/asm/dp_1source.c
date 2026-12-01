// AArch64 rbit/rev/clz/cls.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xDAC00041 0x5AC00041 0xDAC003FE 0xDAC00441 0x5AC00441 0xDAC007FE
// EXPECT_WORDS: 0xDAC00C41 0x5AC00841 0xDAC00FFE 0xDAC01041 0x5AC01041 0xDAC013FE
// EXPECT_WORDS: 0xDAC01441 0x5AC01441 0xDAC017FE 0xDAC00841 0xDAC0081E
int main() {
#if defined(__aarch64__)
    asm {
        rbit x1, x2
        rbit w1, w2
        rbit x30, xzr
        rev16 x1, x2
        rev16 w1, w2
        rev16 x30, xzr
        rev x1, x2
        rev w1, w2
        rev x30, xzr
        clz x1, x2
        clz w1, w2
        clz x30, xzr
        cls x1, x2
        cls w1, w2
        cls x30, xzr
        rev32 x1, x2
        rev32 x30, x0
    }
#endif
    return 0;
}
