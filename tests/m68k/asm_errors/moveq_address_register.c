// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'moveq' needs a data register as its destination, not 'a0'
// rcc rejects this asm block: MOVEQ only loads a data register.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        moveq #1,a0
    }
#endif
    return 0;
}
