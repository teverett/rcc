// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'int' takes 1 operand, not 0
// TARGET: 8086
// rcc rejects this asm block (int no operand).
int main() {
#if defined(__8086__)
    asm {
        nop
        int
    }
#endif
    return 0;
}
