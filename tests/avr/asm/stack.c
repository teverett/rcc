// AVR push/pop.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x920F 0x93FF 0x931F 0x900F 0x91FF 0x911F
int main() {
#if defined(__AVR__)
    asm {
        push r0
        push r31
        push r17
        pop r0
        pop r31
        pop r17
    }
#endif
    return 0;
}
