// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'dmb' can't take a condition code
// rcc rejects this asm block: barriers live in the unconditional space and take no condition.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        dmbeq ish
        nop
    }
#endif
    return 0;
}
