// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movwf' needs exactly 1 operand(s)
// EXPECT_ERROR_TEXT: in 'movwf 0x20, f'
// rcc rejects this asm block: MOVWF has only an f operand (no destination).
int main() {
#if defined(__PIC16__)
    asm {
        movwf 0x20, f
        nop
    }
#endif
    return 0;
}
