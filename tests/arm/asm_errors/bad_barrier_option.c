// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ish' isn't a valid 'isb' option
// rcc rejects this asm block: isb only defines the sy option.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        isb ish
        nop
    }
#endif
    return 0;
}
