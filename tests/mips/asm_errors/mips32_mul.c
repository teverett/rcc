// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mul' is a MIPS32 instruction; this target implements MIPS II with R4000 CP0
// rcc rejects this asm block: MIPS32's three-operand mul.
int x;
int main() {
#if defined(__R10000__)
    asm {
        mul t0,t1,t2
        nop
    }
#endif
    return 0;
}
