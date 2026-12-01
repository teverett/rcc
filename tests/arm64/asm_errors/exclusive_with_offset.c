// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldxr' takes a plain '[xn]' address with no offset in 'ldxr x0, [x1+8]'
// rcc rejects this asm block: exclusive loads take a plain [xn] address.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldxr x0, [x1+8]
        nop
main_done:
    }
#endif
    return 0;
}
