// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'xchg' needs a register and a register or memory operand
// TARGET: 8086
// rcc rejects this asm block (xchg imm).
int main() {
#if defined(__8086__)
    asm {
        nop
        xchg ax, 5
    }
#endif
    return 0;
}
