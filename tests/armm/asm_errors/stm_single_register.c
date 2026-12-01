// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'stm' needs at least two registers in its 32-bit encoding
// rcc rejects this asm block: 32-bit STM with one register is UNPREDICTABLE.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        stm r0, r1
        nop
    }
#endif
    return 0;
}
