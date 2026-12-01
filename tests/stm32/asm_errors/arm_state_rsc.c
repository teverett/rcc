// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rsc' isn't an ARMv7-M instruction
// rcc rejects this asm block: RSC exists only in ARM state, which a Cortex-M3 doesn't have.
int main() {
#if defined(__STM32__)
    asm {
        nop
        rsc r0, r1, r2
    }
#endif
    return 0;
}
