// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a general-purpose register
// rcc rejects this asm block: a number where a register belongs.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        add r3,r4,5
        nop
    Pdone:
    }
#endif
    return 0;
}
