// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: system register 'midr_el1' is read-only in 'msr midr_el1, x0'
// rcc rejects this asm block: midr_el1 is read-only.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        msr midr_el1, x0
        nop
main_done:
    }
#endif
    return 0;
}
