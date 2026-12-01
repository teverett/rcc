// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: shift count 32 out of 0..31
// rcc rejects this asm block: a shift count above 31.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        sll %o1,32,%o2
    }
#endif
    return 0;
}
