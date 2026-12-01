// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a constant, not a register
// rcc rejects this asm block: a register where an immediate belongs.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        addi r3,r4,r5
        nop
    Pdone:
    }
#endif
    return 0;
}
