// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lfsr': literal 4096 doesn't fit the 12-bit FSR
// EXPECT_ERROR_TEXT: in 'lfsr 0, 0x1000'
// rcc rejects this asm block: an FSR holds 12 bits.
int main() {
#if defined(__PIC18__)
    asm {
        lfsr 0, 0x1000
        nop
    }
#endif
    return 0;
}
