// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldm.n' has no 16-bit encoding for these operands
// rcc rejects this asm block: 16-bit LDM needs a low base register.
int main() {
#if defined(__STM32__)
    asm {
        nop
        ldm.n r8, r0, r1
        nop
    }
#endif
    return 0;
}
