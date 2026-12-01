// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'daddu' is a 64-bit MIPS III instruction
// rcc rejects this asm block: a 64-bit MIPS III instruction.
int x;
int main() {
#if defined(__R10000__)
    asm {
        daddu t0,t1,t2
        nop
    }
#endif
    return 0;
}
