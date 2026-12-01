// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: operand must be a register
// rcc rejects this asm block: a number where the destination register goes.
int x;
int main() {
#if defined(__R10000__)
    asm {
        addiu 5,t1,1
        nop
    }
#endif
    return 0;
}
