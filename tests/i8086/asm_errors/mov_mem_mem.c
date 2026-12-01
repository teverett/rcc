// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'mov' has no form with these operands
// TARGET: 8086
// rcc rejects this asm block (mov mem,mem).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov [bx], [si]
    }
#endif
    return 0;
}
