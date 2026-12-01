// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: address 4096 is beyond
// EXPECT_ERROR_TEXT: in 'call 4096'
// rcc rejects this asm block: GOTO/CALL carry an 11-bit word address (0-0x7FF).
int main() {
#if defined(__PIC16__)
    asm {
        call 4096
        nop
    }
#endif
    return 0;
}
