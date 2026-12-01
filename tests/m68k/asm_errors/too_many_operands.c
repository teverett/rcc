// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'clr' takes one operand, got 2
// rcc rejects this asm block: CLR takes one operand.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        clr.l d0,d1
    }
#endif
    return 0;
}
