// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: coprocessors p10/p11 are the floating-point extension's space
// rcc rejects this asm block: p10/p11 are the FPU.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        mcr p10, 0, r0, c1, c2, 3
        nop
    }
#endif
    return 0;
}
