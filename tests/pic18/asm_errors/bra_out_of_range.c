// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: outside the 11-bit branch range (-1024 to 1023)
// EXPECT_ERROR_TEXT: in 'bra 0x1fff'
// rcc rejects this asm block: BRA reaches only 1024 words either way.
int main() {
#if defined(__PIC18__)
    asm {
        bra 0x1fff
        nop
    }
#endif
    return 0;
}
