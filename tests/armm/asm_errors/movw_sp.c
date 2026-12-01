// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movw' operand 1 can't be sp or pc
// rcc rejects this asm block: MOVW with sp is UNPREDICTABLE.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        movw sp, 0
        nop
    }
#endif
    return 0;
}
