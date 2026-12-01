// PIC18 rotates (RLCF, RLNCF, RRCF, RRNCF), the hardware multiplies (MULWF, MULLW into
// PRODH:PRODL), DAW, and the bit instructions BCF, BSF and BTG. The skipped block holds the forms
// whose words EXPECT_WORDS checks (from tests/isa/pic18.txt); the rest runs on gpsim, and each
// check in main() contributes one result bit.
// EXPECT_WORDS: 0x3400 0x3525 0x4625 0x307F 0x33FF 0x42D8 0x4025 0x0200 0x0325 0x0D00 0x0DFF 0x0007 0x9000 0x9B25 0x8E7F 0x8910 0x76D8 0x74D8
// EXPECT: 8191
unsigned char v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        rlcf 0x00, w
        rlcf 0x25, w, banked
        rlncf 0x25, f
        rrcf 0x7f, w
        rrcf 0xff, f, 1
        rrncf 0xd8, f
        rrncf 0x25, 0, access
        mulwf 0x00
        mulwf 0x25, banked
        mullw 0
        mullw 255
        daw
        bcf 0x00, 0
        bcf 0x125, 5
        bsf 0x7f, 7
        bsf 0x10, 4, banked
        btg 0xd8, 3
        btg 0xfd8, 2
skip:
        movlw 0x81
        movwf g_v0
        bcf STATUS, 0
        rlcf g_v0, f
        rlcf g_v0, w
        movwf g_v1
        movlw 0x81
        movwf g_v2
        rlncf g_v2, f
        movlw 0x81
        movwf g_v3
        bsf STATUS, 0
        rrcf g_v3, f
        movlw 0x02
        movwf g_v4
        rrncf g_v4, f
        rrncf g_v4, f, access
        movlw 13
        movwf g_v5
        movlw 11
        mulwf g_v5
        movff PRODL, g_v6
        movff PRODH, g_v7
        movlw 200
        mullw 3
        movff PRODL, g_v8
        movff PRODH, g_v9
        movlw 0x15
        addlw 0x27
        daw
        movwf g_v10
        movlw 0x99
        addlw 0x01
        daw
        movwf g_v11
        clrf g_v12
        rlcf g_v12, f
        movlw 0x0F
        movwf g_v13
        btg g_v13, 0
        btg g_v13, 7, 0
        bsf g_v13, 6
        bcf g_v13, 6
    }
#endif
    return (v0 == 0x02) + (v1 == 0x05) * 2 + (v2 == 0x03) * 4 + (v3 == 0xC0) * 8 + (v4 == 0x80) * 16 +
           (v6 == 0x8F) * 32 + (v7 == 0) * 64 + (v8 == 0x58) * 128 + (v9 == 2) * 256 + (v10 == 0x42) * 512 +
           (v11 == 0) * 1024 + (v12 == 1) * 2048 + (v13 == 0x8E) * 4096;
}
