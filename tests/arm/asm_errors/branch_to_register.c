// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a label
// rcc rejects this asm block: b takes a label, not a register.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        b r0
        nop
    }
#endif
    return 0;
}
