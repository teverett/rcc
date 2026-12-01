// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: holds the shift count (r1h)
// rcc rejects this asm block: R1 contains the count register.
int main() {
#if defined(__M16C__)
    asm {
        nop
        sha.w r1h,r1
        nop
    }
#endif
    return 0;
}
