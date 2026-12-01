// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldadd' is an ARMv8.1 LSE atomic instruction; this ARMv8.0-A target doesn't have it in 'ldadd x0, x1, [x2]'
// rcc rejects this asm block: LSE atomics are ARMv8.1; this target is ARMv8.0-A.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldadd x0, x1, [x2]
        nop
main_done:
    }
#endif
    return 0;
}
