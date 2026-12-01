// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'umac' is a LEON-specific extension
// rcc rejects this asm block: a LEON-only extension.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        umac %o1,%o2,%o3
    }
#endif
    return 0;
}
