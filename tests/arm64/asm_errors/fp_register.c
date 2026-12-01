// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: floating-point/SIMD register 'd0' isn't supported on this target in 'ldr d0, [x0]'
// rcc rejects this asm block: floating-point registers are rejected even in an integer load.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldr d0, [x0]
        nop
main_done:
    }
#endif
    return 0;
}
