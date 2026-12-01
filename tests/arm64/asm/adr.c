// AArch64 adr.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x10000041 0xD503201F 0x10000001 0xD503201F 0xD503201F 0x10FFFFDE
// EXPECT_WORDS: 0x30000022 0x00000000
int main() {
#if defined(__aarch64__)
    asm {
        adr x1, T0
        nop
        T0:
        T1:
        adr x1, T1
        T2:
        nop
        nop
        adr x30, T2
        adr x2, T3
        db 0
        T3:
        db 0, 0, 0
    }
#endif
    return 0;
}
