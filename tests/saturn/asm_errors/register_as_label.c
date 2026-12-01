// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'b' is a register name and can't be defined as a symbol
// EXPECT_ERROR_TEXT: in 'b: halt'
// rcc rejects this asm block: a register name can't be a label.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        b: halt
    }
#endif
    return 0;
}
