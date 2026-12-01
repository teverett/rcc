// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: rA in the range of registers loaded
// rcc rejects this asm block: lmw loading over its own base register.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        lmw r3,0(r4)
        nop
    Pdone:
    }
#endif
    return 0;
}
