// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: undefined symbol 'nowhere'
// EXPECT_ERROR_TEXT: in 'ljmp nowhere'
// rcc rejects this asm block: every jump target must be defined.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        ljmp nowhere
        nop
    }
#endif
    return 0;
}
