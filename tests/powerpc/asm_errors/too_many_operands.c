// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'neg' takes 2 operands, not 3
// rcc rejects this asm block: too many operands.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        neg r3,r4,r5
        nop
    Pdone:
    }
#endif
    return 0;
}
