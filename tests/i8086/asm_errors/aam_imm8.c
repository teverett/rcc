// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'aam' takes no operands
// TARGET: 8086
// rcc rejects this asm block (aam imm8).
int main() {
#if defined(__8086__)
    asm {
        nop
        aam 16
    }
#endif
    return 0;
}
