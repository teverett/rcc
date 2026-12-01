// AVR sbi/cbi/sbic/sbis on the low 32 I/O registers.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x9A00 0x9AFF 0x9A2B 0x9800 0x98FF 0x982B 0x9900 0x99FF 0x992B 0x9B00 0x9BFF 0x9B2B
int main() {
#if defined(__AVR__)
    asm {
        sbi 0, 0
        sbi 31, 7
        sbi 5, 3
        cbi 0, 0
        cbi 31, 7
        cbi 5, 3
        sbic 0, 0
        sbic 31, 7
        sbic 5, 3
        sbis 0, 0
        sbis 31, 7
        sbis 5, 3
    }
#endif
    return 0;
}
