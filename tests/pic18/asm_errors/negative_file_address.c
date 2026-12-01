// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: file register address -1 is outside the 12-bit data space
// EXPECT_ERROR_TEXT: in 'movf -1, w'
// rcc rejects this asm block: a file register address can't be negative.
int main() {
#if defined(__PIC18__)
    asm {
        movf -1, w
        nop
    }
#endif
    return 0;
}
