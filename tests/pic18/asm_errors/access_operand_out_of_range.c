// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'clrf': RAM-access operand must be
// EXPECT_ERROR_TEXT: in 'clrf 0x25, 2'
// rcc rejects this asm block: the RAM-access operand is a single bit.
int main() {
#if defined(__PIC18__)
    asm {
        clrf 0x25, 2
        nop
    }
#endif
    return 0;
}
