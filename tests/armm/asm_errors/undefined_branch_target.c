// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: the branch target doesn't exist.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        b nowhere
        nop
    }
#endif
    return 0;
}
