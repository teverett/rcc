// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: interrupt flags from 'i' and 'f'
// rcc rejects this asm block: M-profile CPS has no A flag.
int main() {
#if defined(__STM32__)
    asm {
        nop
        cpsie a
        nop
    }
#endif
    return 0;
}
