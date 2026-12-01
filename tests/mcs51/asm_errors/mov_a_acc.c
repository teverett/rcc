// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'mov a,acc' isn't a valid instruction
// EXPECT_ERROR_TEXT: in 'mov a, acc'
// rcc rejects this asm block: Intel documents MOV A,ACC as invalid.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mov a, acc
        nop
    }
#endif
    return 0;
}
