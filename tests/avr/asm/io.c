// AVR in/out over the 64 I/O registers.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0xB000 0xB7FF 0xB70F 0xB800 0xBFFF 0xBF0D
int main() {
#if defined(__AVR__)
    asm {
        in r0, 0
        in r31, 63
        in r16, imm 0x3f
        out 0, r0
        out 63, r31
        out 0x3d, r16
    }
#endif
    return 0;
}
