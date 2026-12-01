// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: has no register to go in
// rcc rejects this asm block: the 32-bit product needs R2R0, R3R1 or A1A0.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mul.w r1,r2
        nop
    }
#endif
    return 0;
}
