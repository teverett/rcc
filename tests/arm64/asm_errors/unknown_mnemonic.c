// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob' in 'frob x0, x1'
// rcc rejects this asm block: rcc rejects an instruction A64 doesn't have.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        frob x0, x1
        nop
main_done:
    }
#endif
    return 0;
}
