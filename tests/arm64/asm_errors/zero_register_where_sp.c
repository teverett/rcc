// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' operand 2 must be a 64-bit register (x0-x30 or sp), not 'xzr' in 'add x0, xzr, 1'
// rcc rejects this asm block: add (immediate) encodes register 31 as sp, so xzr isn't allowed.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x0, xzr, 1
        nop
main_done:
    }
#endif
    return 0;
}
