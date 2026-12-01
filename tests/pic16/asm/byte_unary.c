// PIC16 COMF/DECF/INCF/MOVF/SWAPF (f,d), CLRF/MOVWF (f) and CLRW, with f at both ends of the
// 7-bit field.
// EXPECT_WORDS: 0x0900 0x09FF 0x0300 0x03FF 0x0A00 0x0AFF 0x0800 0x08FF 0x0E00 0x0EFF
// EXPECT_WORDS: 0x0180 0x01FF 0x0080 0x00FF 0x0100
// EXPECT: -17340
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        comf 0x00, w
        comf 0x7f, f
        decf 0x00, w
        decf 0x7f, f
        incf 0x00, w
        incf 0x7f, f
        movf 0x00, w
        movf 0x7f, f
        swapf 0x00, w
        swapf 0x7f, f
        clrf 0x00
        clrf 0x7f
        movwf 0x00
        movwf 0x7f
        clrw
skip:
        movlw 0x8D
        movwf g_r
        comf g_r, f
        incf g_r, f
        incf g_r, f
        decf g_r, f
        swapf g_r, w
        movwf g_r+1
        movf g_r+1, f
        clrw
        movf g_r+1, w
        clrf g_r+1
        addwf g_r+1, f
        clrw
        swapf g_r+1, w
        xorwf g_r+1, f
        comf g_r+1, w
        comf g_r+1, f
        incf g_r+1, f
        movwf g_r
        comf g_r, f
        swapf g_r, f
    }
#endif
    return r;
}
