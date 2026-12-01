// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldc' is a coprocessor instruction; this target has no coprocessor
// rcc rejects this asm block: a coprocessor load.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ldc [%o1],%c3
    }
#endif
    return 0;
}
