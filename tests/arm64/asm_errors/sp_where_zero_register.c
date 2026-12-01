// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'adds' operand 1 must be a 64-bit register (x0-x30 or xzr), not 'sp' in 'adds sp, x1, 1'
// rcc rejects this asm block: a flag-setting add encodes register 31 as xzr, so sp isn't allowed.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        adds sp, x1, 1
        nop
main_done:
    }
#endif
    return 0;
}
