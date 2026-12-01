// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' takes 'rd, rn, rm{, shift amount} | rn, rm, extend {amount} | rn, imm{, lsl 12}' in 'add x0, x1'
// rcc rejects this asm block: add needs three or four operands.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x0, x1
        nop
main_done:
    }
#endif
    return 0;
}
