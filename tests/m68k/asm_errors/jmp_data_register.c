// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'jmp' can't use a data register ('d0') as its target
// rcc rejects this asm block: JMP needs a control addressing mode.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        jmp d0
    }
#endif
    return 0;
}
