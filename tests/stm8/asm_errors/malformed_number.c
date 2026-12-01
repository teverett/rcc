// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: malformed number '$1G'
// rcc rejects this asm block: a bad hex digit.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,#$1G
        nop
    }
#endif
    return 0;
}
