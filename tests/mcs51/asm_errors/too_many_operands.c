// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'mov' takes 2 operands, got 3
// EXPECT_ERROR_TEXT: in 'mov a, #1, #2'
// rcc rejects this asm block: MOV takes two operands.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mov a, #1, #2
        nop
    }
#endif
    return 0;
}
