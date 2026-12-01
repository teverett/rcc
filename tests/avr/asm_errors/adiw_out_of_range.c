// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'adiw': immediate out of range 0..63
// rcc rejects this asm block: adiw's K is 6 bits.
int main() {
#if defined(__AVR__)
    asm {
        nop
        adiw r24, 64
        nop
    }
#endif
    return 0;
}
