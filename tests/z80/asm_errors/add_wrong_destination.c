// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' needs 'a', 'hl', 'ix' or 'iy' as its first operand
// rcc rejects this asm block: ADD into a register other than A/HL/IX/IY.
int main() {
#if defined(__Z80__)
    asm {
        nop
        add b, c
        nop
    }
#endif
    return 0;
}
