// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: only has a 16-bit encoding: low registers
// rcc rejects this asm block: MULS has no 32-bit encoding, and the 16-bit one only takes r0-r7.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        muls r8, r9, r8
        nop
    }
#endif
    return 0;
}
