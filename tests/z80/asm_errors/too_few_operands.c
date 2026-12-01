// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' takes 2 operand(s), not 1
// rcc rejects this asm block: too few operands.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld a
        nop
    }
#endif
    return 0;
}
