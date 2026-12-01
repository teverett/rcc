// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'P' is a register name and can't be defined as a symbol
// EXPECT_ERROR_TEXT: in 'P=5'
// rcc rejects this asm block: the real Saturn's P pointer isn't modeled, so P=5 is not an equate.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        P=5
    }
#endif
    return 0;
}
