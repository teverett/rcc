// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: a coprocessor register (c0-c15)
// rcc rejects this asm block: a coprocessor register ARM does not have.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        mcr p15, 0, r0, c16, c0, 0
        nop
    }
#endif
    return 0;
}
