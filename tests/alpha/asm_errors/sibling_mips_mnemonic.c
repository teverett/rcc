// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'addiu'
// rcc rejects this asm block: a MIPS instruction, which has no Alpha counterpart.
int main() {
#if defined(__alpha__)
    asm {
        nop
        addiu t0,t1,4
        nop
    }
#endif
    return 0;
}
