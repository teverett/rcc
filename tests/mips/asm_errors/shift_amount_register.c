// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: shift amount must be a constant, not a register
// rcc rejects this asm block: a register as sll's shift amount (that's sllv).
int x;
int main() {
#if defined(__R10000__)
    asm {
        sll t0,t1,t2
        nop
    }
#endif
    return 0;
}
