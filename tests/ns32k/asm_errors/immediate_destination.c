// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: an immediate can only be a read operand
// rcc rejects this asm block: an immediate can't be written.
int main() {
#if defined(__NS32K__)
    asm {
        movd r0, $5
    }
#endif
    return 0;
}
