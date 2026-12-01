// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: number '99999999999' is too large
// EXPECT_ERROR_TEXT: in 'movlw 99999999999'
// rcc rejects this asm block: the constant doesn't fit 32 bits.
int main() {
#if defined(__PIC18__)
    asm {
        movlw 99999999999
        nop
    }
#endif
    return 0;
}
