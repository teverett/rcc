// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'add' immediate must be a constant; use %lo(symbol)
// rcc rejects this asm block: a label where a constant immediate belongs.
int x;
int main() {
#if defined(__SPARC__)
    asm {
    sk_1:
        add %o1,sk_1,%o0
    }
#endif
    return 0;
}
