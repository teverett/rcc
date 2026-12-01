// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere'
// EXPECT_ERROR_TEXT: in 'goto nowhere'
// rcc rejects this asm block: the label doesn't exist.
int main() {
#if defined(__PIC18__)
    asm {
        goto nowhere
        nop
    }
#endif
    return 0;
}
