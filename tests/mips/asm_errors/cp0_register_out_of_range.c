// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: CP0 register 32 out of 0..31
// rcc rejects this asm block: CP0 register 32.
int x;
int main() {
#if defined(__R10000__)
    asm {
        mfc0 t0,32
        nop
    }
#endif
    return 0;
}
