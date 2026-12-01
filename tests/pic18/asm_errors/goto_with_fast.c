// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'goto' needs exactly 1 operand
// EXPECT_ERROR_TEXT: in 'goto 0, 1'
// rcc rejects this asm block: GOTO has no shadow-register select.
int main() {
#if defined(__PIC18__)
    asm {
        goto 0, 1
        nop
    }
#endif
    return 0;
}
