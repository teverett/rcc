// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' has no form with these operands
// rcc rejects this asm block: a register name the Z80 doesn't have.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld q, a
        nop
    }
#endif
    return 0;
}
