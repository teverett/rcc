// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs a numeric constant
// rcc rejects this asm block: li with a label instead of a constant.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        li r3,Pdone
        nop
    Pdone:
    }
#endif
    return 0;
}
