// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a condition
// rcc rejects this asm block: zz isn't a condition code.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        it zz
        nop
        nop
    }
#endif
    return 0;
}
