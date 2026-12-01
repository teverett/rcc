// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'clrf' needs exactly 1 operand(s)
// EXPECT_ERROR_TEXT: in 'clrf'
// rcc rejects this asm block: CLRF needs its file register.
int main() {
#if defined(__PIC16__)
    asm {
        clrf
        nop
    }
#endif
    return 0;
}
