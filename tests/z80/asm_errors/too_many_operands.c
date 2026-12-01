// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inc' takes 1 operand(s), not 2
// rcc rejects this asm block: too many operands.
int main() {
#if defined(__Z80__)
    asm {
        nop
        inc a, b
        nop
    }
#endif
    return 0;
}
