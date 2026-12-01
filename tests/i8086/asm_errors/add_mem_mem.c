// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'add' has no form with these operands
// TARGET: 8086
// rcc rejects this asm block (add mem,mem).
int main() {
#if defined(__8086__)
    asm {
        nop
        add [bx], [si]
    }
#endif
    return 0;
}
