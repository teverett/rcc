// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a short branch can't target the very next instruction
// rcc rejects this asm block: an 8-bit displacement of 0 means the 16-bit form.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        bra.s next
    next:
    }
#endif
    return 0;
}
