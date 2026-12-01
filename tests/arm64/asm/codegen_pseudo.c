// AArch64 the code generator's own spellings.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF9400040 0xB94003FE 0xF9000040 0xB90003FD 0x39400040 0x39C00040
// EXPECT_WORDS: 0x39000040 0x79400040 0x79C00040 0x79000040 0x9108D021 0x9100005F
int main() {
#if defined(__aarch64__)
    asm {
        ldind x2, x0
        ldind sp, w30
        stind x2, x0
        stind sp, w29
        ldindb x2, w0
        ldindsb x2, w0
        stindb x2, w0
        ldindh x2, w0
        ldindsh x2, w0
        stindh x2, w0
        addlo x1, x1, K10
        K10 = 0x12345234
        addlo sp, x2, K11
        K11 = 0x1000
    }
#endif
    return 0;
}
