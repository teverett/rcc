// AVR two-register aliases: lsl/rol/tst/clr encode as add/adc/and/eor rd, rd.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x0C00 0x0FFF 0x0F00 0x1C00 0x1FFF 0x1F00 0x2000 0x23FF 0x2300 0x2400 0x27FF 0x2700
int main() {
#if defined(__AVR__)
    asm {
        lsl r0
        lsl r31
        lsl r16
        rol r0
        rol r31
        rol r16
        tst r0
        tst r31
        tst r16
        clr r0
        clr r31
        clr r16
    }
#endif
    return 0;
}
