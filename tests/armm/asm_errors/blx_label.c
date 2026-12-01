// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: ARMv7-M has no 'blx label'
// rcc rejects this asm block: BLX (immediate) switches to ARM state, which M-profile lacks.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        blx target
        target:
        nop
    }
#endif
    return 0;
}
