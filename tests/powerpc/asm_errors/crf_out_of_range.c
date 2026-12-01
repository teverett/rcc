// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown register 'cr8'
// rcc rejects this asm block: a condition register field past cr7.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        cmpw cr8,r3,r4
        nop
    Pdone:
    }
#endif
    return 0;
}
