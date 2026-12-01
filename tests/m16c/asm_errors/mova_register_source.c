// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mova' needs a memory operand
// rcc rejects this asm block: MOVA takes a memory addressing mode.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mova r1,r0
        nop
    }
#endif
    return 0;
}
