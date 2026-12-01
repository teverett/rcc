// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a general-purpose register
// rcc rejects this asm block: an FPR in an integer instruction.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        add r3,r4,f5
        nop
    Pdone:
    }
#endif
    return 0;
}
