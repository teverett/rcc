// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldd' needs an even-numbered register pair
// rcc rejects this asm block: LDD into an odd register.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ldd [%o1],%o1
    }
#endif
    return 0;
}
