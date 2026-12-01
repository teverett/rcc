// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: the branch target doesn't exist.
int main() {
#if defined(__STM32__)
    asm {
        nop
        b nowhere
        nop
    }
#endif
    return 0;
}
