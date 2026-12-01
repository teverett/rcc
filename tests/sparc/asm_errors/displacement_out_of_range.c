// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' immediate 4096 out of -4096..4095
// rcc rejects this asm block: a load displacement out of range.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ld [%o1+4096],%o0
    }
#endif
    return 0;
}
