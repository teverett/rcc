// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'nop' takes 0 operands, not 1
// rcc rejects this asm block: an operand on nop.
int x;
int main() {
#if defined(__R10000__)
    asm {
        nop t0
        nop
    }
#endif
    return 0;
}
