// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: trap vector 16 out of range 0..15
// rcc rejects this asm block: TRAP takes vectors 0-15.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        trap #16
    }
#endif
    return 0;
}
