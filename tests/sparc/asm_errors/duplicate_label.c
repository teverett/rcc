// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: label 'sk_1' is defined twice
// rcc rejects this asm block: a label defined twice.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        sk_1: nop
        sk_1: nop
    }
#endif
    return 0;
}
