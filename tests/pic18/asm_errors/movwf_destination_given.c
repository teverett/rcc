// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movwf' needs 1 to 2 operands
// EXPECT_ERROR_TEXT: in 'movwf 0x25, w, 0'
// rcc rejects this asm block: MOVWF has no destination operand.
int main() {
#if defined(__PIC18__)
    asm {
        movwf 0x25, w, 0
        nop
    }
#endif
    return 0;
}
