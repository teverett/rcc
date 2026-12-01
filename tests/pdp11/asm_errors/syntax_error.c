// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: missing ')'
// rcc rejects this asm block: An unbalanced parenthesis.
int main() {
#if defined(__PDP11__)
    asm {
        mov #(3,r0
    }
#endif
    return 0;
}
