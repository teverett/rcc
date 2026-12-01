// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: operand must be a register
// rcc rejects this asm block: a register name MIPS doesn't have.
int x;
int main() {
#if defined(__R10000__)
    asm {
        addu t0,t1,r5
        nop
    }
#endif
    return 0;
}
