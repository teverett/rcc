// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of range 1..32
// rcc rejects this asm block: ssat saturates to 1..32 bits.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ssat r0, 33, r1
        nop
    }
#endif
    return 0;
}
