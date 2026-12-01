// AVR jmp/call to absolute byte addresses across the 32 KB flash.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x940C 0x0000 0x940C 0x091A 0x940C 0x3FFF 0x940E 0x0000 0x940E 0x091A 0x940E 0x3FFF
int main() {
#if defined(__AVR__)
    asm {
        jmp 0x0
        jmp 0x1234
        jmp 0x7ffe
        call 0x0
        call 0x1234
        call 0x7ffe
    }
#endif
    return 0;
}
