// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' operand 4 must be a shift (lsl, lsr or asr), not 'ror 1' in 'add x0, x1, x2, ror 1'
// rcc rejects this asm block: add/sub have no ror shift (shift type 11 is reserved).
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x0, x1, x2, ror 1
        nop
main_done:
    }
#endif
    return 0;
}
