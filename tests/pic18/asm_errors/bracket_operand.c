// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bracketed operands aren't part of this target's dialect
// EXPECT_ERROR_TEXT: in 'movwf [0x25]'
// rcc rejects this asm block: PIC18 operands are never bracketed.
int main() {
#if defined(__PIC18__)
    asm {
        movwf [0x25]
        nop
    }
#endif
    return 0;
}
