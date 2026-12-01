// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: the 8080's compare-immediate is 'cp n' on the Z80
// rcc rejects this asm block: the 8080's CPI n, which is a different Z80 instruction.
int main() {
#if defined(__Z80__)
    asm {
        nop
        cpi 5
        nop
    }
#endif
    return 0;
}
