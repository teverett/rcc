// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: nowhere isn't defined.
int main() {
#if defined(__8080__)
    asm {
        nop
        jmp nowhere
        nop
    }
#endif
    return 0;
}
