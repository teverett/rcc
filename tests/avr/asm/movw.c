// AVR movw on even register pairs.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x010F 0x01F0 0x01C1
int main() {
#if defined(__AVR__)
    asm {
        movw r0, r30
        movw r30, r0
        movw r24, r2
    }
#endif
    return 0;
}
