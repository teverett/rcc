// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: L=1 is a 64-bit comparison
// rcc rejects this asm block: a 64-bit compare (L=1).
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        cmp cr0,1,r3,r4
        nop
    Pdone:
    }
#endif
    return 0;
}
