// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'nop' takes no operand
// EXPECT_ERROR_TEXT: in 'nop 1'
// rcc rejects this asm block: NOP takes no operand.
int main() {
#if defined(__PIC16__)
    asm {
        nop 1
        nop
    }
#endif
    return 0;
}
