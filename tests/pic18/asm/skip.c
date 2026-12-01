// PIC18 compare/test-and-skip and count-and-skip instructions: CPFSEQ, CPFSGT, CPFSLT (unsigned),
// TSTFSZ, DECFSZ, DCFSNZ, INCFSZ, INFSNZ, BTFSC, BTFSS. The skipped block holds the forms whose
// words EXPECT_WORDS checks (from tests/isa/pic18.txt); the rest runs on gpsim, and each check in
// main() contributes one result bit.
// EXPECT_WORDS: 0x6200 0x6325 0x647F 0x6525 0x60E8 0x6125 0x66E8 0x6680 0x2E25 0x2D25 0x4C7F 0x4F25 0x3ED8 0x3E25 0x48D8 0x4BFF 0xB000 0xB910 0xAE7F 0xAC10
// EXPECT: 1023
unsigned char v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        cpfseq 0x00
        cpfseq 0x25, banked
        cpfsgt 0x7f
        cpfsgt 0x125
        cpfslt 0xfe8
        cpfslt 0x25, 1
        tstfsz 0xe8
        tstfsz 0xf80, access
        decfsz 0x25, f
        decfsz 0x25, w, banked
        dcfsnz 0x7f, w
        dcfsnz 0x125, f
        incfsz 0xd8, f
        incfsz 0x25, 1, 0
        infsnz 0xfd8, w
        infsnz 0xff, f, 1
        btfsc 0x00, 0
        btfsc 0x10, 4, banked
        btfss 0x7f, 7
        btfss 0x10, 6, 0
skip:
        clrf g_v0
        movlw 5
        movwf g_v1
        cpfseq g_v1
        bsf g_v0, 0
        movlw 6
        cpfseq g_v1
        bsf g_v0, 1
        movlw 4
        cpfsgt g_v1
        bsf g_v0, 2
        movlw 5
        cpfsgt g_v1, access
        bsf g_v0, 3
        movlw 6
        cpfslt g_v1
        bsf g_v0, 4
        movlw 0x90
        movwf g_v2
        movlw 0x03
        cpfslt g_v2
        bsf g_v0, 5
        clrf g_v3
        tstfsz g_v3
        bsf g_v0, 6
        tstfsz g_v1, 0
        bsf g_v0, 7
        movlw 3
        movwf g_v4
        clrf g_v5
loop1:
        incf g_v5, f
        decfsz g_v4, f
        bra loop1
        movlw 3
        movwf g_v6
        clrf g_v7
loop2:
        incf g_v7, f
        dcfsnz g_v6, f
        bra out2
        bra loop2
out2:
        movlw 0xFE
        movwf g_v8
        clrf g_v9
loop3:
        incf g_v9, f
        incfsz g_v8, f
        bra loop3
        movlw 0xFD
        movwf g_v10
        clrf g_v11
loop4:
        incf g_v11, f
        infsnz g_v10, f
        bra out4
        bra loop4
out4:
        movlw 0x81
        movwf g_v12
        clrf g_v13
        btfsc g_v12, 7
        bsf g_v13, 0
        btfsc g_v12, 6
        bsf g_v13, 1
        btfss g_v12, 0
        bsf g_v13, 2
        btfss g_v12, 1, access
        bsf g_v13, 3
    }
#endif
    return (v0 == 0xAA) + (v4 == 0) * 2 + (v5 == 3) * 4 + (v6 == 0) * 8 + (v7 == 3) * 16 + (v8 == 0) * 32 +
           (v9 == 2) * 64 + (v10 == 0) * 128 + (v11 == 3) * 256 + (v13 == 9) * 512;
}
