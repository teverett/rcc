// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'nop' takes no operands
// TARGET: 8086
// rcc rejects this asm block (nop an operand).
int main() {
#if defined(__8086__)
    asm {
        nop
        nop 1
    }
#endif
    return 0;
}
