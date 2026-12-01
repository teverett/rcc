// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldi': immediate out of range -128..255
// rcc rejects this asm block: ldi's K is 8 bits.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ldi r16, 256
        nop
    }
#endif
    return 0;
}
