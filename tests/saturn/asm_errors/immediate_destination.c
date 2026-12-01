// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'mov' needs a register operand
// EXPECT_ERROR_TEXT: in 'mov 5, a'
// rcc rejects this asm block: mov's destination must be a register.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        mov 5, a
    }
#endif
    return 0;
}
