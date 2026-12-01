// AVR lpm (implied, Z, Z+) and spm.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x95C8 0x9004 0x91F4 0x9005 0x91D5 0x95E8
int main() {
#if defined(__AVR__)
    asm {
        lpm
        lpm r0, (r30)
        lpm r31, (r30)
        lpm r0, ai (r30)
        lpm r29, ai (r30)
        spm
    }
#endif
    return 0;
}
