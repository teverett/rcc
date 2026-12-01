// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'and' immediate 0x1234 can't be encoded as a logical (bitmask) immediate in 'and x0, x1, 0x1234'
// rcc rejects this asm block: 0x1234 isn't a rotated run of ones replicated across the register.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        and x0, x1, 0x1234
        nop
main_done:
    }
#endif
    return 0;
}
