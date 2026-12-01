// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: immediate -1 out of 0..65535
// rcc rejects this asm block: a negative UIMM.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        ori r3,r4,-1
        nop
    Pdone:
    }
#endif
    return 0;
}
