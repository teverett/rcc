// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'fset' needs a flag
// rcc rejects this asm block: the flags are C, D, Z, S, B, O, I, U.
int main() {
#if defined(__M16C__)
    asm {
        nop
        fset q
        nop
    }
#endif
    return 0;
}
