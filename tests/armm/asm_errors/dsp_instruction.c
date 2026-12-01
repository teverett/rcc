// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'smlabb' is part of the ARMv7E-M DSP extension
// rcc rejects this asm block: SMLABB belongs to ARMv7E-M (Cortex-M4/M7 DSP), not ARMv7-M.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        smlabb r0, r1, r2, r3
        nop
    }
#endif
    return 0;
}
