// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be '(reg)'
// rcc rejects this asm block: a jump target that is not a '(reg)' operand.
int main() {
#if defined(__alpha__)
    asm {
        nop
        jsr ra,t12
        nop
    }
#endif
    return 0;
}
