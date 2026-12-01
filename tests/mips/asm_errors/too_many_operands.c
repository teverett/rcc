// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mult' takes 2 operands, not 3
// rcc rejects this asm block: an extra operand.
int x;
int main() {
#if defined(__R10000__)
    asm {
        mult t0,t1,t2
        nop
    }
#endif
    return 0;
}
