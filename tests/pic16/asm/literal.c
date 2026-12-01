// PIC16 literal instructions MOVLW/ADDLW/SUBLW/ANDLW/IORLW/XORLW (11 xxxx kkkk kkkk), including
// both ends of the byte and negative literals taken as two's complement.
// EXPECT_WORDS: 0x3000 0x30FF 0x3E00 0x3EFF 0x3C00 0x3CFF 0x3900 0x39FF 0x3800 0x38FF 0x3A00 0x3AFF
// EXPECT_WORDS: 0x30FF 0x3E80 0x3C5A
// EXPECT: 22539
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        movlw 0
        movlw 255
        addlw 0
        addlw 255
        sublw 0
        sublw 255
        andlw 0
        andlw 255
        iorlw 0
        iorlw 255
        xorlw 0
        xorlw 255
        movlw -1
        addlw -128
        sublw 0x5a
skip:
        movlw 0x10
        addlw -1
        sublw 0x1A
        movwf g_r
        movlw 0xF5
        andlw 0x3C
        iorlw 0x42
        xorlw 0x2E
        movwf g_r+1
    }
#endif
    return r;
}
