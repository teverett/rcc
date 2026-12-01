// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'return' takes no operand
// EXPECT_ERROR_TEXT: in 'return 0'
// rcc rejects this asm block: RETURN takes no operand.
int main() {
#if defined(__PIC16__)
    asm {
        return 0
        nop
    }
#endif
    return 0;
}
