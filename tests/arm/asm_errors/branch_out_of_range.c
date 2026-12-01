// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of 24-bit range
// rcc rejects this asm block: the target is beyond b's 24-bit word offset.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        b L0
        org 0x4000000
        L0:
        nop
    }
#endif
    return 0;
}
