// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'vadd' is a floating-point/SIMD instruction
// rcc rejects this asm block: this target has no floating-point unit.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        vadd.f32 s0, s1, s2
        nop
    }
#endif
    return 0;
}
