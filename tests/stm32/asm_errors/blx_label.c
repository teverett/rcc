// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: ARMv7-M has no 'blx label'
// rcc rejects this asm block: BLX (immediate) switches to ARM state, which M-profile lacks.
int main() {
#if defined(__STM32__)
    asm {
        nop
        blx target
        target:
        nop
    }
#endif
    return 0;
}
