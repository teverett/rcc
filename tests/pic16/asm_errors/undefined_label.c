// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// EXPECT_ERROR_TEXT: in 'goto nowhere'
// rcc rejects this asm block: the GOTO target isn't defined anywhere.
int main() {
#if defined(__PIC16__)
    asm {
        goto nowhere
        nop
    }
#endif
    return 0;
}
