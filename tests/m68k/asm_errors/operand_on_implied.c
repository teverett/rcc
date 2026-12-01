// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'nop' takes no operands, got 1
// rcc rejects this asm block: NOP takes no operand.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        nop d0
    }
#endif
    return 0;
}
