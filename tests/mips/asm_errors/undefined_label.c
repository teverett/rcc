// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: a branch to a label that doesn't exist.
int x;
int main() {
#if defined(__R10000__)
    asm {
        bne t0,zero,nowhere
        nop
        nop
    }
#endif
    return 0;
}
