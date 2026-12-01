// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: bit number 8 out of range 0..7
// rcc rejects this asm block: a memory bit number is 0-7.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        bset #8,(a0)
    }
#endif
    return 0;
}
