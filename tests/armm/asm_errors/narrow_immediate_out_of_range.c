// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movs.n' has no 16-bit encoding for these operands
// rcc rejects this asm block: 16-bit MOVS takes an 8-bit immediate.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        movs.n r0, 256
        nop
    }
#endif
    return 0;
}
