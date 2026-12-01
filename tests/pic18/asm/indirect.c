// PIC18 data addressing beyond the Access Bank: LFSR with FSR1/FSR2 and their INDF/POSTINC
// registers, MOVFF between full 12-bit addresses (including an SFR, WREG), and MOVLB with banked
// (a = 1) access to bank 2, both explicit and from a full 12-bit address. The skipped block holds
// the forms whose words EXPECT_WORDS checks (from tests/isa/pic18.txt); the rest runs on gpsim,
// and each check in main() contributes one result bit.
// EXPECT_WORDS: 0xC000 0xF07F 0xCFD8 0xF020 0xC123 0xFFEF 0xCFFF 0xF000 0xC2FF 0xFF80 0xEE00 0xF000 0xEE11 0xF023 0xEE2F 0xF0FF 0xEE00 0xF080 0x0100 0x0105 0x010F
// EXPECT: 127
unsigned char v0, v1, v2, v3, v4, v5, v6;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        movff 0x0, 0x7f
        movff 0xfd8, 0x20
        movff 0x123, 0xfef
        movff 0xfff, 0x0
        movff 0x2ff, 0xf80
        lfsr 0, 0x0
        lfsr 1, 0x123
        lfsr 2, 0xfff
        lfsr 0, 0x80
        movlb 0
        movlb 5
        movlb 15
skip:
        lfsr 1, g_v0
        movlw 0x11
        movwf 0xFE6
        movlw 0x22
        movwf 0xFE7
        movff g_v0, g_v2
        movlw 0x5C
        movff 0xFE8, g_v3
        movlb 2
        movlw 0x77
        movwf 0x34, banked
        movff 0x234, g_v4
        lfsr 2, 0x234
        movf 0xFDF, w
        movwf g_v5
        incf 0x234, f
        movff 0x234, g_v6
        movlb 0
    }
#endif
    return (v0 == 0x11) + (v1 == 0x22) * 2 + (v2 == 0x11) * 4 + (v3 == 0x5C) * 8 + (v4 == 0x77) * 16 +
           (v5 == 0x77) * 32 + (v6 == 0x78) * 64;
}
