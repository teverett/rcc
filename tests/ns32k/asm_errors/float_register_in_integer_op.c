// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: is a floating-point register
// rcc rejects this asm block: an integer operand can't name f0-f7.
int main() {
#if defined(__NS32K__)
    asm {
        movd f0, r1
    }
#endif
    return 0;
}
