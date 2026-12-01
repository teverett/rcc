// AVR adiw/sbiw on the four upper register pairs.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x9600 0x96DF 0x9665 0x96BA 0x9700 0x97DF 0x9765 0x97BA
int main() {
#if defined(__AVR__)
    asm {
        adiw r24, 0
        adiw r26, 63
        adiw r28, 21
        adiw r30, 42
        sbiw r24, 0
        sbiw r26, 63
        sbiw r28, 21
        sbiw r30, 42
    }
#endif
    return 0;
}
