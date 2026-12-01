// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: file address -1 doesn't fit
// EXPECT_ERROR_TEXT: in 'clrf -1'
// rcc rejects this asm block: a file address can't be negative.
int main() {
#if defined(__PIC16__)
    asm {
        clrf -1
        nop
    }
#endif
    return 0;
}
