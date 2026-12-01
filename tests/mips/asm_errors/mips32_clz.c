// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'clz' is a MIPS32 instruction
// rcc rejects this asm block: MIPS32's clz.
int x;
int main() {
#if defined(__R10000__)
    asm {
        clz t0,t1
        nop
    }
#endif
    return 0;
}
