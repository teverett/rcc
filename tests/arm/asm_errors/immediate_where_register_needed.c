// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a core register (r0-r15), not '5'
// rcc rejects this asm block: multiply takes registers only.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        mul r0, r1, 5
        nop
    }
#endif
    return 0;
}
