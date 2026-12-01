// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ish' isn't a valid 'isb' option (only sy is defined) in 'isb ish'
// rcc rejects this asm block: isb only defines the sy option.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        isb ish
        nop
main_done:
    }
#endif
    return 0;
}
