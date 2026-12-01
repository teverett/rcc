// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rlf' belongs to the PIC16
// EXPECT_ERROR_TEXT: in 'rlf 0x25, f'
// rcc rejects this asm block: RLF is PIC16's rotate; PIC18 has RLCF.
int main() {
#if defined(__PIC18__)
    asm {
        rlf 0x25, f
        nop
    }
#endif
    return 0;
}
