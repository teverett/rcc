// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of range 1..31
// rcc rejects this asm block: ror #0 is the RRX encoding, not a rotate.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ror r0, r1, 0
        nop
    }
#endif
    return 0;
}
