// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'setend' isn't an ARMv7-M instruction
// rcc rejects this asm block: SETEND exists only in the A/R profiles.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        setend be
        nop
    }
#endif
    return 0;
}
