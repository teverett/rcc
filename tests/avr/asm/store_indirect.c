// AVR st through X/Y/Z, plain, post-increment and pre-decrement.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x920C 0x939C 0x920D 0x939D 0x920E 0x939E 0x8208 0x8398 0x9209 0x9399 0x920A 0x939A
// EXPECT_WORDS: 0x8200 0x8390 0x9201 0x9391 0x9202 0x9392
int main() {
#if defined(__AVR__)
    asm {
        st (r26), r0
        st (r26), r25
        st ai (r26), r0
        st ai (r26), r25
        st -(r26), r0
        st -(r26), r25
        st (r28), r0
        st (r28), r25
        st ai (r28), r0
        st ai (r28), r25
        st -(r28), r0
        st -(r28), r25
        st (r30), r0
        st (r30), r25
        st ai (r30), r0
        st ai (r30), r25
        st -(r30), r0
        st -(r30), r25
    }
#endif
    return 0;
}
