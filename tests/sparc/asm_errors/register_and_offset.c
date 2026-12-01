// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: an address is reg+reg or reg+constant, not both
// rcc rejects this asm block: an address with two registers and an offset.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ld [%o1+%o2+4],%o0
    }
#endif
    return 0;
}
