// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldc' needs a control register destination
// rcc rejects this asm block: LDC writes a control register.
int main() {
#if defined(__M16C__)
    asm {
        nop
        ldc 5,r0
        nop
    }
#endif
    return 0;
}
