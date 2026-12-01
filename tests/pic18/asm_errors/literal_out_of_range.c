// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movlw': literal 256 doesn't fit in a byte
// EXPECT_ERROR_TEXT: in 'movlw 256'
// rcc rejects this asm block: a literal is one byte.
int main() {
#if defined(__PIC18__)
    asm {
        movlw 256
        nop
    }
#endif
    return 0;
}
