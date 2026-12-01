// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'p1' is a predefined name and can't be a label
// EXPECT_ERROR_TEXT: in 'p1: nop'
// rcc rejects this asm block: SFR names are reserved.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        p1: nop
        nop
    }
#endif
    return 0;
}
