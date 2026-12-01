// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' needs a memory operand '[address]'
// rcc rejects this asm block: a load address without brackets.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ld %o1,%o0
    }
#endif
    return 0;
}
