// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a floating-point register
// rcc rejects this asm block: a GPR as an FP load's target.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        lfd r1,0(r3)
        nop
    Pdone:
    }
#endif
    return 0;
}
