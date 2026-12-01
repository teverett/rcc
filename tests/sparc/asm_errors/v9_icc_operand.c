// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: '%icc' is a SPARC V9 condition-code register
// rcc rejects this asm block: a SPARC V9 condition-code register operand.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        bne %icc,sk_1
        nop
    sk_1:
    }
#endif
    return 0;
}
