// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'btg' needs 2 to 3 operands
// EXPECT_ERROR_TEXT: in 'btg 0x25'
// rcc rejects this asm block: BTG needs a bit number.
int main() {
#if defined(__PIC18__)
    asm {
        btg 0x25
        nop
    }
#endif
    return 0;
}
