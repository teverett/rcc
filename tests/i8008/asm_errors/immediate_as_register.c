// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' needs a register name (a/b/c/d/e/h/l/m), not an expression
// rcc rejects this asm block: add takes a register, not an immediate (that's adi).
int main() {
#if defined(__8008__)
    asm {
        hlt
        add 5
        hlt
    }
#endif
    return 0;
}
