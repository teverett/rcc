// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bit number -1 must be 0-7
// EXPECT_ERROR_TEXT: in 'btfss 0x03, -1'
// rcc rejects this asm block: bit numbers are 0-7.
int main() {
#if defined(__PIC16__)
    asm {
        btfss 0x03, -1
        nop
    }
#endif
    return 0;
}
