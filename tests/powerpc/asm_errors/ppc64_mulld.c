// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is a 64-bit PowerPC instruction
// rcc rejects this asm block: a 64-bit-only multiply.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        mulld r3,r4,r5
        nop
    Pdone:
    }
#endif
    return 0;
}
