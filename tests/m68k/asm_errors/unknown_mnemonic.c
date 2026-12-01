// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: an unknown mnemonic.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        frob d0
    }
#endif
    return 0;
}
