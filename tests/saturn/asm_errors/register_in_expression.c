// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: register 'c' can't be used inside an expression
// EXPECT_ERROR_TEXT: in 'mov a, c+4'
// rcc rejects this asm block: a register isn't a symbol, so it can't be added to.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        mov a, c+4
    }
#endif
    return 0;
}
