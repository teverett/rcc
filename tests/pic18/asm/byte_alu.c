// PIC18 byte-oriented ALU instructions (f, d, a and f, a forms): ADDWF, ADDWFC, ANDWF, IORWF,
// XORWF, SUBWF, SUBWFB, SUBFWB, COMF, NEGF, SETF, CLRF, MOVF, MOVWF, SWAPF, INCF, DECF, with d
// as w/f and 0/1 and a as access/banked and 0/1. The skipped block holds the forms whose words
// EXPECT_WORDS checks (from tests/isa/pic18.txt); the rest runs on gpsim, and each vN global must
// hold the value its check in main() names (one result bit each).
// EXPECT_WORDS: 0x2625 0x2525 0x207F 0x16D8 0x10D8 0x1B25 0x5E25 0x5825 0x57FF 0x5000 0x1E25 0x6B25 0x6925 0x6C80 0x6EE8 0x3A25 0x2A25 0x0625
// EXPECT: 16383
unsigned char v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        addwf 0x25, f
        addwf 0x25, w, banked
        addwfc 0x7f, w
        andwf 0xd8, f
        iorwf 0xfd8, w
        xorwf 0x125, f
        subwf 0x25, 1, 0
        subwfb 0x25, 0, access
        subfwb 0xff, f, 1
        movf 0x00, w
        comf 0x25, f
        clrf 0x125
        setf 0x25, banked
        negf 0xf80, access
        movwf 0xfe8
        swapf 0x25, f
        incf 0x25, f
        decf 0x25, f
skip:
        movlw 0x30
        movwf g_v0
        movlw 0x04
        addwf g_v0, f
        movlw 0xF0
        addwf g_v0, w
        movwf g_v1
        clrf g_v2
        movlw 5
        addwfc g_v2, 1, 0
        movlw 0x0F
        andwf g_v0, w
        movwf g_v3
        movlw 0x50
        iorwf g_v3, f, access
        movlw 0xFF
        xorwf g_v3, 0
        movwf g_v4
        movlw 0x10
        movwf g_v5
        movlw 0x03
        subwf g_v5, f
        movlw 0x20
        movwf g_v6
        movlw 0x01
        bcf STATUS, 0
        subwfb g_v6, f
        movlw 0x05
        movwf g_v7
        movlw 0x09
        bsf STATUS, 0
        subfwb g_v7, f
        movlw 0x3C
        movwf g_v8
        comf g_v8, f
        movlw 0x03
        movwf g_v9
        negf g_v9
        setf g_v10, access
        clrf g_v11
        movf g_v11, f
        btfsc STATUS, 2
        incf g_v11, f
        movlw 0xA5
        movwf g_v12
        swapf g_v12, f
        movlw 0x12
        movwf g_v13, 0
        incf g_v13, f
        incf g_v13, f
        decf g_v13, f
    }
#endif
    return (v0 == 0x34) + (v1 == 0x24) * 2 + (v2 == 6) * 4 + (v3 == 0x54) * 8 + (v4 == 0xAB) * 16 +
           (v5 == 0x0D) * 32 + (v6 == 0x1E) * 64 + (v7 == 4) * 128 + (v8 == 0xC3) * 256 + (v9 == 0xFD) * 512 +
           (v10 == 0xFF) * 1024 + (v11 == 1) * 2048 + (v12 == 0x5A) * 4096 + (v13 == 0x13) * 8192;
}
