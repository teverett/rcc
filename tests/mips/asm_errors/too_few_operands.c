// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addu' takes 3 operands, not 2
// rcc rejects this asm block: a missing operand.
int x;
int main() {
#if defined(__R10000__)
    asm {
        addu t0,t1
        nop
    }
#endif
    return 0;
}
