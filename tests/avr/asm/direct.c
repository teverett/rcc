// AVR lds/sts with a 16-bit data address (always the two-word form).
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x9000 0x0000 0x91F0 0xFFFF 0x9100 0x0100 0x9200 0x0000 0x93F0 0xFFFF 0x9300 0x08FF
int main() {
#if defined(__AVR__)
    asm {
        lds r0, 0x0
        lds r31, 0xffff
        lds r16, 0x100
        sts 0x0, r0
        sts 0xffff, r31
        sts 0x8ff, r16
    }
#endif
    return 0;
}
