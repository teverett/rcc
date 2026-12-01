// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a floating-point register
// rcc rejects this asm block: an integer register in a floating-point instruction.
int main() {
#if defined(__alpha__)
    asm {
        nop
        addt t0,f1,f2
        nop
    }
#endif
    return 0;
}
