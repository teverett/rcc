// PIC16 byte-oriented ALU instructions with both destinations (00 oooo dfff ffff):
// ADDWF/ANDWF/IORWF/XORWF/SUBWF, d written as w/f and as 0/1.
// The image must contain the EXPECT_WORDS (from tests/isa/pic16.txt), and running it on gpsim
// must leave main's result equal to EXPECT.
// EXPECT_WORDS: 0x0725 0x07A5 0x0525 0x05A5 0x0425 0x04A5 0x0625 0x06A5 0x0225 0x02A5
// EXPECT: 5428
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        addwf 0x25, w
        addwf 0x25, f
        andwf 0x25, 0
        andwf 0x25, 1
        iorwf 0x25, w
        iorwf 0x25, f
        xorwf 0x25, w
        xorwf 0x25, f
        subwf 0x25, w
        subwf 0x25, f
skip:
        movlw 0x30
        movwf g_r
        movlw 0x04
        addwf g_r, f
        movlw 0x0F
        andwf g_r, w
        movwf g_r+1
        movlw 0x10
        iorwf g_r+1, f
        movlw 0x01
        xorwf g_r+1, f
        movlw 0x0C
        subwf g_r, f
        movf g_r, w
        subwf g_r, w
        iorwf g_r, f
        movlw 0x0C
        addwf g_r, f
    }
#endif
    return r;
}
