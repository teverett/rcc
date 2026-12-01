// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov' takes 'rd, rm | rd, imm' in 'mov x0, x1, x2'
// rcc rejects this asm block: mov takes two operands.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        mov x0, x1, x2
        nop
main_done:
    }
#endif
    return 0;
}
