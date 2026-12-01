// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'nowhere' in 'cbz x0, nowhere'
// rcc rejects this asm block: the branch target isn't defined anywhere.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        cbz x0, nowhere
        nop
main_done:
    }
#endif
    return 0;
}
