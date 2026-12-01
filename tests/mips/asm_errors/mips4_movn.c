// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movn' is a MIPS IV instruction
// rcc rejects this asm block: MIPS IV's movn.
int x;
int main() {
#if defined(__R10000__)
    asm {
        movn t0,t1,t2
        nop
    }
#endif
    return 0;
}
