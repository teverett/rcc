// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: shift amount 32 out of 0..31
// rcc rejects this asm block: a shift count past 31.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        srawi r3,r4,32
        nop
    Pdone:
    }
#endif
    return 0;
}
