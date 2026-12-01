// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'pushl' belongs to the PIC18 extended instruction set
// EXPECT_ERROR_TEXT: in 'pushl 5'
// rcc rejects this asm block: PUSHL needs XINST = 1.
int main() {
#if defined(__PIC18__)
    asm {
        pushl 5
        nop
    }
#endif
    return 0;
}
