// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: immediate 0x1234 can't be encoded as a Thumb-2 modified immediate
// rcc rejects this asm block: 0x1234 isn't a Thumb-2 modified immediate.
int main() {
#if defined(__STM32__)
    asm {
        nop
        and r0, r1, 0x1234
        nop
    }
#endif
    return 0;
}
