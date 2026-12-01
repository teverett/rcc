// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: syntax error at column 23: extraneous input '!' expecting NEWLINE in 'ldr x0, [x1+8]!'
// rcc rejects this asm block: pre-index writeback is the prefix wb, not a trailing '!'.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldr x0, [x1+8]!
        nop
main_done:
    }
#endif
    return 0;
}
