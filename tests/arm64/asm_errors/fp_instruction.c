// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'fadd' is a floating-point/Advanced SIMD instruction; this target doesn't support floating point in 'fadd d0, d1, d2'
// rcc rejects this asm block: this target has no floating-point support.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        fadd d0, d1, d2
        nop
main_done:
    }
#endif
    return 0;
}
