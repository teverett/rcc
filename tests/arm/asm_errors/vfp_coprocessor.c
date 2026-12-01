// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: VFP/Advanced SIMD
// rcc rejects this asm block: p10/p11 are the VFP/Advanced SIMD space, not generic coprocessors.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        mrc p10, 7, r0, c1, c0, 0
        nop
    }
#endif
    return 0;
}
