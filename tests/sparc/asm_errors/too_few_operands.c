// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' takes 3 operands, not 2
// rcc rejects this asm block: too few operands.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        add %o1,%o2
    }
#endif
    return 0;
}
