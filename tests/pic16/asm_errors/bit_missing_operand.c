// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'bcf' needs exactly 2 operand(s)
// EXPECT_ERROR_TEXT: in 'bcf 0x03'
// rcc rejects this asm block: BCF needs both f and b.
int main() {
#if defined(__PIC16__)
    asm {
        bcf 0x03
        nop
    }
#endif
    return 0;
}
