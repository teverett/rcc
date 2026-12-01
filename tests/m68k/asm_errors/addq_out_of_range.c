// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: quick value 9 out of range 1..8
// rcc rejects this asm block: ADDQ takes 1 to 8.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        addq.l #9,d0
    }
#endif
    return 0;
}
