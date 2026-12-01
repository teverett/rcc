// AVR ld through X/Y/Z, plain, post-increment and pre-decrement.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x900C 0x919C 0x900D 0x919D 0x900E 0x919E 0x8008 0x8198 0x9009 0x9199 0x900A 0x919A
// EXPECT_WORDS: 0x8000 0x8190 0x9001 0x9191 0x9002 0x9192
int main() {
#if defined(__AVR__)
    asm {
        ld r0, (r26)
        ld r25, (r26)
        ld r0, ai (r26)
        ld r25, ai (r26)
        ld r0, -(r26)
        ld r25, -(r26)
        ld r0, (r28)
        ld r25, (r28)
        ld r0, ai (r28)
        ld r25, ai (r28)
        ld r0, -(r28)
        ld r25, -(r28)
        ld r0, (r30)
        ld r25, (r30)
        ld r0, ai (r30)
        ld r25, ai (r30)
        ld r0, -(r30)
        ld r25, -(r30)
    }
#endif
    return 0;
}
