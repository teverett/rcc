// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldr' operand 2 must be an address '[xn...]' or a label, not 'x1' in 'ldr x0, x1'
// rcc rejects this asm block: a load address must be bracketed.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldr x0, x1
        nop
main_done:
    }
#endif
    return 0;
}
