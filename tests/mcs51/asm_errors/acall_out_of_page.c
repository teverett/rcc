// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: is outside the 2K page of the next instruction
// EXPECT_ERROR_TEXT: in 'acall 0x1000'
// rcc rejects this asm block: ACALL only reaches its own 2K page.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        acall 0x1000
        nop
    }
#endif
    return 0;
}
