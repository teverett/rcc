// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'ldp'
// rcc rejects this asm block: LDP is an AArch64 (ARMv8-A) instruction, not ARMv7-M.
int main() {
#if defined(__STM32__)
    asm {
        ldp x0, x1, [sp]
    }
#endif
    return 0;
}
