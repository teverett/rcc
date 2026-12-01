// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'b' operand 1 must be a label, not 'x0' in 'b x0'
// rcc rejects this asm block: b takes a label; br branches to a register.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        b x0
        nop
main_done:
    }
#endif
    return 0;
}
