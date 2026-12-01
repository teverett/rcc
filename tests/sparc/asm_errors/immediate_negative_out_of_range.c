// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sub' immediate -4097 out of -4096..4095
// rcc rejects this asm block: a simm13 immediate out of range.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        sub %o1,-4097,%o0
    }
#endif
    return 0;
}
