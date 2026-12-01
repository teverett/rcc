// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'retlw' needs exactly 1 operand
// EXPECT_ERROR_TEXT: in 'retlw'
// rcc rejects this asm block: RETLW needs its literal.
int main() {
#if defined(__PIC18__)
    asm {
        retlw
        nop
    }
#endif
    return 0;
}
