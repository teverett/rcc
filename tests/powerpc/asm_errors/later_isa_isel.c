// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is from a later Power ISA or Book E
// rcc rejects this asm block: isel, from a later Power ISA.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        isel r3,r4,r5,2
        nop
    Pdone:
    }
#endif
    return 0;
}
