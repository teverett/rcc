// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: with rA = rD is an invalid form
// rcc rejects this asm block: an update load with rA = rD.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        lbzu r3,1(r3)
        nop
    Pdone:
    }
#endif
    return 0;
}
