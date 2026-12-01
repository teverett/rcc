// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lsl' shift amount 32 is out of range 0..31
// rcc rejects this asm block: LSL shifts by 0..31.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        lsls r0, r1, 32
        nop
    }
#endif
    return 0;
}
