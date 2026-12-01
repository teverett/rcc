// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'call': the shadow-register select must be 0, 1 or 'fast'
// EXPECT_ERROR_TEXT: in 'call 0, 2'
// rcc rejects this asm block: CALL's s operand is a single bit.
int main() {
#if defined(__PIC18__)
    asm {
        call 0, 2
        nop
    }
#endif
    return 0;
}
