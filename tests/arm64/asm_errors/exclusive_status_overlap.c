// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'stxr' status register w1 is also a source or base register (unpredictable) in 'stxr w1, x1, [x2]'
// rcc rejects this asm block: the status register can't also be the stored register.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        stxr w1, x1, [x2]
        nop
main_done:
    }
#endif
    return 0;
}
