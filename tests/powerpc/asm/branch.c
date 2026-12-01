// I-form branches: relative, absolute and linking.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x48000004 0x48000000 0x60000000 0x4BFFFFFC 0x48000009 0x60000000 0x48000102 0x49FFFFFF
int main() {
#if defined(__POWERPC__)
    asm {
        b Pa0
    Pa0:
    Pa1:
        b Pa1
    Pa2:
        nop
        b Pa2
        bl Pa3
        nop
    Pa3:
        ba 0x100
        bla 0x1FFFFFC
    }
#endif
    return 0;
}
