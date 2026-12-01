// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'mov' takes 2 operands, not 1
// TARGET: 8086
// rcc rejects this asm block (mov one operand).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax
    }
#endif
    return 0;
}
