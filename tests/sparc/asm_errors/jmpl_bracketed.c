// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmpl' takes an address without brackets
// rcc rejects this asm block: a bracketed JMPL address.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        jmpl [%o1],%o7
        nop
    }
#endif
    return 0;
}
