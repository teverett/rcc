// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldrb' operand 1 must be a 32-bit register (w0-w30 or wzr), not 'x0' in 'ldrb x0, [x1]'
// rcc rejects this asm block: ldrb loads into a 32-bit register.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldrb x0, [x1]
        nop
main_done:
    }
#endif
    return 0;
}
