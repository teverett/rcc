// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown register '%o8'
// rcc rejects this asm block: a register number past %o7.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        add %o1,%o2,%o8
    }
#endif
    return 0;
}
