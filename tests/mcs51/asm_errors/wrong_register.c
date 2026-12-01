// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: undefined symbol 'r8'
// EXPECT_ERROR_TEXT: in 'mov a, r8'
// rcc rejects this asm block: the working registers are R0-R7.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mov a, r8
        nop
    }
#endif
    return 0;
}
