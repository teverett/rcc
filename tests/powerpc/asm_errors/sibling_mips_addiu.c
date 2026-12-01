// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'addiu'
// rcc rejects this asm block: a MIPS instruction.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        addiu t0,t1,1
        nop
    Pdone:
    }
#endif
    return 0;
}
