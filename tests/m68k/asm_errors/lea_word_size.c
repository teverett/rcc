// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'lea' can't take a .w size
// rcc rejects this asm block: LEA is long-only.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        lea.w (a0),a1
    }
#endif
    return 0;
}
