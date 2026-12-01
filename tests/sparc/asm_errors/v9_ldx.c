// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldx' is a SPARC V9 instruction; this target implements SPARC V8
// rcc rejects this asm block: a SPARC V9 instruction on this V8 target.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ldx [%o1],%o2
    }
#endif
    return 0;
}
