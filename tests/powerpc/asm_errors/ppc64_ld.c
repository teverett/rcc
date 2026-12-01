// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is a 64-bit PowerPC instruction
// rcc rejects this asm block: a 64-bit-only load.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        ld r3,0(r4)
        nop
    Pdone:
    }
#endif
    return 0;
}
