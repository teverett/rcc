// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'goto': address 1048576 is beyond the 20-bit GOTO/CALL range
// EXPECT_ERROR_TEXT: in 'goto 0x100000'
// rcc rejects this asm block: GOTO's target is 20 bits.
int main() {
#if defined(__PIC18__)
    asm {
        goto 0x100000
        nop
    }
#endif
    return 0;
}
