// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mla' takes 'rd, rn, rm, ra'
// rcc rejects this asm block: mla needs an accumulator.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        mla r0, r1, r2
        nop
    }
#endif
    return 0;
}
