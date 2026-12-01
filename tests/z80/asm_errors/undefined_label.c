// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: a jump to a label that isn't defined.
int main() {
#if defined(__Z80__)
    asm {
        nop
        jp nowhere
        nop
    }
#endif
    return 0;
}
