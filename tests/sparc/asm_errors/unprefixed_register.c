// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'o1' (SPARC register names take a '%' prefix: '%o1')
// rcc rejects this asm block: a register name without its '%'.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        add %o0,o1,%o0
    }
#endif
    return 0;
}
