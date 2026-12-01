// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' operand 2 must be a 64-bit register (x0-x30 or xzr), not 'w1' in 'add x0, w1, x2'
// rcc rejects this asm block: every register of a data-processing instruction has the destination's width.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x0, w1, x2
        nop
main_done:
    }
#endif
    return 0;
}
