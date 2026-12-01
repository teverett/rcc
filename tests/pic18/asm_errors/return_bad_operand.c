// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'return': the shadow-register select must be 0, 1 or 'fast'
// EXPECT_ERROR_TEXT: in 'return 2'
// rcc rejects this asm block: RETURN's s operand is a single bit.
int main() {
#if defined(__PIC18__)
    asm {
        return 2
        nop
    }
#endif
    return 0;
}
