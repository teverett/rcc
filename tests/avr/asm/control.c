// AVR no-operand control instructions.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x0000 0x9409 0x9509 0x9508 0x9518 0x9588 0x95A8 0x9598
int main() {
#if defined(__AVR__)
    asm {
        nop
        ijmp
        icall
        ret
        reti
        sleep
        wdr
        break
    }
#endif
    return 0;
}
