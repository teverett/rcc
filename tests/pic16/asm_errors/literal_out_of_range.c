// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: literal 256 doesn't fit in a byte
// EXPECT_ERROR_TEXT: in 'movlw 256'
// rcc rejects this asm block: a literal is one byte (0-255, or -128..-1 as two's complement).
int main() {
#if defined(__PIC16__)
    asm {
        movlw 256
        nop
    }
#endif
    return 0;
}
