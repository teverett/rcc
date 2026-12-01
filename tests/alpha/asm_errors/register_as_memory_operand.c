// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a memory operand
// rcc rejects this asm block: a register where a memory operand is required.
int main() {
#if defined(__alpha__)
    asm {
        nop
        ldq t0,t1
        nop
    }
#endif
    return 0;
}
