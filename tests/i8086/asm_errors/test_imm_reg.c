// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'test' has no form with these operands
// TARGET: 8086
// rcc rejects this asm block (test imm,reg).
int main() {
#if defined(__8086__)
    asm {
        nop
        test 5, ax
    }
#endif
    return 0;
}
