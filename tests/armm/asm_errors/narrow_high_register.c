// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'adds.n' has no 16-bit encoding for these operands
// rcc rejects this asm block: 16-bit ADDS only encodes r0-r7.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        adds.n r8, r8, 1
        nop
    }
#endif
    return 0;
}
