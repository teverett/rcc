// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: shift amount 32 out of 0..31
// rcc rejects this asm block: a shift amount of 32.
int x;
int main() {
#if defined(__R10000__)
    asm {
        sll t0,t1,32
        nop
    }
#endif
    return 0;
}
