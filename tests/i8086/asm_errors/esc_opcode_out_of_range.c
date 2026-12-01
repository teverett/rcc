// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'esc' opcode must be a number 0..63
// TARGET: 8086
// rcc rejects this asm block (esc opcode out of range).
int main() {
#if defined(__8086__)
    asm {
        nop
        esc 64, [bx]
    }
#endif
    return 0;
}
