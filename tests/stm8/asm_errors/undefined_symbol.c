// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: every symbol must resolve.
int main() {
#if defined(__STM8__)
    asm {
        nop
        jp nowhere
        nop
    }
#endif
    return 0;
}
