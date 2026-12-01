// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: a branch to a label that doesn't exist.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        bra nowhere
    }
#endif
    return 0;
}
