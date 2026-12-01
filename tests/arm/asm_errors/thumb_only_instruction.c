// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'cbz'
// rcc rejects this asm block: cbz exists only in the Thumb instruction set.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        cbz r0, L0
        L0:
        nop
    }
#endif
    return 0;
}
