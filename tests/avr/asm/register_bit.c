// AVR bst/bld/sbrc/sbrs.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0xFA00 0xFBF7 0xF800 0xF9F7 0xFC00 0xFDF7 0xFE00 0xFFF7
int main() {
#if defined(__AVR__)
    asm {
        bst r0, 0
        bst r31, 7
        bld r0, 0
        bld r31, 7
        sbrc r0, 0
        sbrc r31, 7
        sbrs r0, 0
        sbrs r31, 7
    }
#endif
    return 0;
}
