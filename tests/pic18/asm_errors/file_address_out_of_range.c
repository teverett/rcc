// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: file register address 4096 is outside the 12-bit data space
// EXPECT_ERROR_TEXT: in 'movwf 0x1000'
// rcc rejects this asm block: the data space is 12 bits wide.
int main() {
#if defined(__PIC18__)
    asm {
        movwf 0x1000
        nop
    }
#endif
    return 0;
}
