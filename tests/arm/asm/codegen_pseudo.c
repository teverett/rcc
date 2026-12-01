// ARM the code generator's zero-offset load/store pseudo-ops.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE5920000 0xE5820000 0xE5D20000 0xE5C20000 0xE1D200B0 0xE1C200B0
// EXPECT_WORDS: 0xE1D200D0 0xE1D200F0
int main() {
#if defined(__ARMV7A__)
    asm {
        ldind r2, r0
        stind r2, r0
        ldindb r2, r0
        stindb r2, r0
        ldindh r2, r0
        stindh r2, r0
        ldindsb r2, r0
        ldindsh r2, r0
    }
#endif
    return 0;
}
