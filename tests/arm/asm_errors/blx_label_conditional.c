// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'blx label' can't take a condition code
// rcc rejects this asm block: BLX (immediate) is unconditional.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        blxeq L0
        L0:
        nop
    }
#endif
    return 0;
}
