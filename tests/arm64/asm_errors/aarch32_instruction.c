// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'push' is an AArch32 instruction, not part of A64 in 'push x0'
// rcc rejects this asm block: push is AArch32-only; A64 has no push/pop.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        push x0
        nop
main_done:
    }
#endif
    return 0;
}
