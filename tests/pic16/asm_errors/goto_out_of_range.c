// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: address 2048 is beyond
// EXPECT_ERROR_TEXT: in 'goto 0x800'
// rcc rejects this asm block: GOTO/CALL carry an 11-bit word address (0-0x7FF).
int main() {
#if defined(__PIC16__)
    asm {
        goto 0x800
        nop
    }
#endif
    return 0;
}
