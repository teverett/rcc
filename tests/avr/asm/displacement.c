// AVR ldd/std with a 0-63 displacement from Y or Z.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x8008 0xADFF 0xA45A 0x8000 0xADF7 0xA452 0x8208 0xAFFF 0xA65A 0x8200 0xAFF7 0xA652
int main() {
#if defined(__AVR__)
    asm {
        ldd r0, 0(r28)
        ldd r31, 63(r28)
        ldd r5, 42(r28)
        ldd r0, 0(r30)
        ldd r31, 63(r30)
        ldd r5, 42(r30)
        std 0(r28), r0
        std 63(r28), r31
        std 42(r28), r5
        std 0(r30), r0
        std 63(r30), r31
        std 42(r30), r5
    }
#endif
    return 0;
}
