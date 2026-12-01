// AVR one-register ops.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x9400 0x95F0 0x9401 0x95F1 0x9402 0x95F2 0x9403 0x95F3 0x940A 0x95FA 0x9405 0x95F5
// EXPECT_WORDS: 0x9406 0x95F6 0x9407 0x95F7
int main() {
#if defined(__AVR__)
    asm {
        com r0
        com r31
        neg r0
        neg r31
        swap r0
        swap r31
        inc r0
        inc r31
        dec r0
        dec r31
        asr r0
        asr r31
        lsr r0
        lsr r31
        ror r0
        ror r31
    }
#endif
    return 0;
}
