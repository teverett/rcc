// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jal' takes 1 operand, not 2
// rcc rejects this asm block: RISC-V's two-operand jal.
int x;
int main() {
#if defined(__R10000__)
    asm {
        jal ra,somewhere
        nop
somewhere:
        nop
    }
#endif
    return 0;
}
