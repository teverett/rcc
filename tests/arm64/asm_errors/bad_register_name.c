// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' operand 1 must be a register (x0-x30, w0-w30, xzr or wzr), not 'x31' in 'add x31, x1, x2'
// rcc rejects this asm block: x31 isn't a register name (number 31 is xzr or sp).
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x31, x1, x2
        nop
main_done:
    }
#endif
    return 0;
}
