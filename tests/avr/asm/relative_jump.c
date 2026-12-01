// AVR rjmp/rcall, backward and forward.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0xCFFF 0xC001 0x0000 0xDFFF 0xD001 0x0000
int main() {
#if defined(__AVR__)
    asm {
        rel_jump_0: rjmp rel_jump_0
        rjmp rel_jump_1
        nop
        rel_jump_1:
        rel_call_0: rcall rel_call_0
        rcall rel_call_1
        nop
        rel_call_1:
    }
#endif
    return 0;
}
