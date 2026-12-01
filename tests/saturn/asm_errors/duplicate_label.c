// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: symbol 'x' is defined more than once
// EXPECT_ERROR_TEXT: in 'x: x: halt'
// rcc rejects this asm block: a label can be defined only once.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        x: x: halt
    }
#endif
    return 0;
}
