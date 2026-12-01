// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' is a 64-bit MIPS III instruction
// rcc rejects this asm block: a 64-bit MIPS III load.
int x;
int main() {
#if defined(__R10000__)
    asm {
        ld t0,0(t1)
        nop
    }
#endif
    return 0;
}
