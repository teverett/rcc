// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldp' loads the same register twice (unpredictable) in 'ldp x0, x0, [x1]'
// rcc rejects this asm block: loading the same register twice is unpredictable.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldp x0, x0, [x1]
        nop
main_done:
    }
#endif
    return 0;
}
