// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: base register of a d(rA) operand must be a general-purpose register
// rcc rejects this asm block: an FPR as a load's base register.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        lwz r3,0(f1)
        nop
    Pdone:
    }
#endif
    return 0;
}
