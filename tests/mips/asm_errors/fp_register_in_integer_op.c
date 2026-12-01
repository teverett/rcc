// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown register '$f2'
// rcc rejects this asm block: an FPU register in an integer instruction.
int x;
int main() {
#if defined(__R10000__)
    asm {
        addu t0,t1,$f2
        nop
    }
#endif
    return 0;
}
