// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: outside the 8-bit branch range (-128 to 127)
// EXPECT_ERROR_TEXT: in 'bz 0x1000'
// rcc rejects this asm block: BZ reaches only 128 words either way.
int main() {
#if defined(__PIC18__)
    asm {
        bz 0x1000
        nop
    }
#endif
    return 0;
}
