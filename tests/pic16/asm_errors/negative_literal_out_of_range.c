// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: literal -129 doesn't fit in a byte
// EXPECT_ERROR_TEXT: in 'addlw -129'
// rcc rejects this asm block: a literal is one byte (0-255, or -128..-1 as two's complement).
int main() {
#if defined(__PIC16__)
    asm {
        addlw -129
        nop
    }
#endif
    return 0;
}
