// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a floating-point register
// rcc rejects this asm block: a GPR in a floating-point instruction.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        fadd f1,f2,r3
        nop
    Pdone:
    }
#endif
    return 0;
}
