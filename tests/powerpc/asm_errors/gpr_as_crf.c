// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a condition register field
// rcc rejects this asm block: a GPR where a CR field belongs.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        mcrf cr1,r3
        nop
    Pdone:
    }
#endif
    return 0;
}
