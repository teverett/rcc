// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: a branch to a label that doesn't exist.
int main() {
#if defined(__AVR__)
    asm {
        nop
        breq nowhere
        nop
    }
#endif
    return 0;
}
