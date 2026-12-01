// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' extend amount 5 is out of range 0..4 in 'add x0, x1, w2, uxtb 5'
// rcc rejects this asm block: an extended-register shift amount is 0-4.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x0, x1, w2, uxtb 5
        nop
main_done:
    }
#endif
    return 0;
}
