// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bracketed memory operands
// EXPECT_ERROR_TEXT: in 'movf [0x20], w'
// rcc rejects this asm block: file registers are named directly, never as a bracketed memory operand.
int main() {
#if defined(__PIC16__)
    asm {
        movf [0x20], w
        nop
    }
#endif
    return 0;
}
