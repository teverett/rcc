// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'fitos' takes 2 operands, not 3
// rcc rejects this asm block: too many operands.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        fitos %f1,%f2,%f3
    }
#endif
    return 0;
}
