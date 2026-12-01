// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'A' is a register name and can't be defined as a symbol
// EXPECT_ERROR_TEXT: in 'A=A+B A'
// rcc rejects this asm block: real Saturn field-select arithmetic isn't part of this dialect.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        A=A+B A
    }
#endif
    return 0;
}
