// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'add' takes 2 operands, got 1
// rcc rejects this asm block: ADD needs two operands.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        add.l d0
    }
#endif
    return 0;
}
