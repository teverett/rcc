// PIC18 literal instructions: ADDLW, ANDLW, IORLW, MOVLW, SUBLW, XORLW and RETLW (as a lookup
// subroutine), with literals from -128 to 255. The skipped block holds the forms whose words
// EXPECT_WORDS checks (from tests/isa/pic18.txt); the rest runs on gpsim, and each check in main()
// contributes one result bit.
// EXPECT_WORDS: 0x0F00 0x0FFF 0x0B7F 0x0BFF 0x0980 0x0900 0x0E7F 0x0E80 0x08FF 0x08FF 0x0A00 0x0A7F 0x0C00 0x0CFF
// EXPECT: 511
unsigned char v0, v1, v2, v3, v4, v5, v6, v7, v8;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        addlw 0
        addlw 255
        andlw 127
        andlw -1
        iorlw -128
        iorlw 0
        movlw 127
        movlw -128
        sublw 255
        sublw -1
        xorlw 0
        xorlw 127
        retlw 0
        retlw -1
skip:
        movlw 0x10
        addlw 0x25
        movwf g_v0
        movlw 0xF3
        andlw 0x3C
        movwf g_v1
        movlw 0x81
        iorlw 0x18
        movwf g_v2
        movlw 0x05
        sublw 0x20
        movwf g_v3
        movlw 0x5A
        xorlw 0xFF
        movwf g_v4
        movlw -1
        movwf g_v5
        movlw 10
        addlw -3
        movwf g_v6
        call get
        movwf g_v7
        movlw 2
        call pick
        movwf g_v8
        bra done
get:
        retlw 0x42
pick:
        addlw -1
        bz one
        retlw 20
one:
        retlw 10
done:
    }
#endif
    return (v0 == 0x35) + (v1 == 0x30) * 2 + (v2 == 0x99) * 4 + (v3 == 0x1B) * 8 + (v4 == 0xA5) * 16 +
           (v5 == 0xFF) * 32 + (v6 == 7) * 64 + (v7 == 0x42) * 128 + (v8 == 20) * 256;
}
