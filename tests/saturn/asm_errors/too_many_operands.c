// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'inc' takes 1 operand, got 2
// EXPECT_ERROR_TEXT: in 'inc a, c'
// rcc rejects this asm block: inc takes exactly one register.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        inc a, c
    }
#endif
    return 0;
}
