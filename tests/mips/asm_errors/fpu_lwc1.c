// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lwc1' is a floating-point (CP1) instruction
// rcc rejects this asm block: a floating-point load (no FPU support).
int x;
int main() {
#if defined(__R10000__)
    asm {
        lwc1 $f0,0(t1)
        nop
    }
#endif
    return 0;
}
