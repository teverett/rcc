// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'inc' takes 1 operand, not 2
// TARGET: 8086
// rcc rejects this asm block (inc two operands).
int main() {
#if defined(__8086__)
    asm {
        nop
        inc ax, bx
    }
#endif
    return 0;
}
