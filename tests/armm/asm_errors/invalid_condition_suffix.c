// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: invalid suffix 'zz' on 'add'
// rcc rejects this asm block: zz isn't a condition code.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        addzz r0, r1, r2
        nop
    }
#endif
    return 0;
}
