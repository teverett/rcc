// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' needs a register name (a/b/c/d/e/h/l/m), not an expression
// rcc rejects this asm block: ADD takes a register; ADI takes the immediate.
int main() {
#if defined(__8080__)
    asm {
        nop
        add 5
        nop
    }
#endif
    return 0;
}
