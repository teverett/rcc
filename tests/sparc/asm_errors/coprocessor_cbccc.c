// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'cba' is a coprocessor instruction
// rcc rejects this asm block: a coprocessor branch.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        cba sk_1
        nop
    sk_1:
    }
#endif
    return 0;
}
