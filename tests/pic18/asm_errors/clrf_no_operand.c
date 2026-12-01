// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'clrf' needs 1 to 2 operands
// EXPECT_ERROR_TEXT: in 'clrf'
// rcc rejects this asm block: CLRF needs a file register.
int main() {
#if defined(__PIC18__)
    asm {
        clrf
        nop
    }
#endif
    return 0;
}
