// 8008 HLT (0x00) and nop (LAA, 0xc0), with upper-case mnemonics.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x00 0xC0 0x00 0xC1 0xC7
int main() {
#if defined(__8008__)
    asm {
        hlt
        nop
        HLT
        LAB
        MOV A, M
    }
#endif
    return 0;
}
