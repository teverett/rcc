// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: syntax error at column 21: token recognition error at: '#' in 'add x0, x1, #1'
// rcc rejects this asm block: this dialect writes immediates without '#'.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x0, x1, #1
        nop
main_done:
    }
#endif
    return 0;
}
