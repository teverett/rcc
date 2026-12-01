// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rfe' is an R2000/R3000-only CP0 instruction
// rcc rejects this asm block: the R2000/R3000-only rfe.
int x;
int main() {
#if defined(__R10000__)
    asm {
        rfe
        nop
    }
#endif
    return 0;
}
