// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'esc' needs an opcode 0..63 and a register or memory operand
// TARGET: 8086
// rcc rejects this asm block (esc imm source).
int main() {
#if defined(__8086__)
    asm {
        nop
        esc 1, 5
    }
#endif
    return 0;
}
