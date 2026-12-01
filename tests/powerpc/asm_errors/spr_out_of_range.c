// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: SPR number 1024 out of 0..1023
// rcc rejects this asm block: an SPR number past 1023.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        mfspr r3,1024
        nop
    Pdone:
    }
#endif
    return 0;
}
