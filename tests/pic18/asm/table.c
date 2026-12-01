// PIC18 table reads and writes: TBLRD and TBLWT in all four table-pointer modes (*, *+, *-, +*),
// reading two RETLW words of program memory back through TABLAT and following TBLPTR's
// post/pre-increment and post-decrement. A TBLWT only loads the holding registers (no EECON1 write
// sequence follows), so its observable effect is on TBLPTR. The image must contain EXPECT_WORDS
// (from tests/isa/pic18.txt); running it on gpsim, each check in main() contributes one result bit.
// EXPECT_WORDS: 0x0008 0x0009 0x000A 0x000B 0x000C 0x000D 0x000E 0x000F
// EXPECT: 255
unsigned char v0, v1, v2, v3, v4, v5, v6, v7;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        tblrd*
        tblrd*+
        tblrd*-
        tblrd+*
        tblwt*
        tblwt*+
        tblwt*-
        tblwt+*
skip:
        movlwcl data
        movwf 0xFF6
        movlwch data
        movwf 0xFF7
        clrf 0xFF8
        tblrd*+
        movff 0xFF5, g_v0
        tblrd*+
        movff 0xFF5, g_v1
        tblrd*
        movff 0xFF5, g_v2
        tblrd*-
        movff 0xFF5, g_v3
        tblrd*-
        movff 0xFF5, g_v4
        tblrd+*
        movff 0xFF5, g_v5
        movlwcl data
        subwf 0xFF6, w
        movwf g_v6
        movlw 0x10
        movwf 0xFF6
        movlw 0x01
        movwf 0xFF7
        tblwt*+
        tblwt*+
        tblwt*-
        tblwt+*
        tblwt*
        movff 0xFF6, g_v7
        clrf 0xFF7
        bra done
data:
        retlw 0x5A
        retlw 0xA5
done:
    }
#endif
    return (v0 == 0x5A) + (v1 == 0x0C) * 2 + (v2 == 0xA5) * 4 + (v3 == 0xA5) * 8 + (v4 == 0x0C) * 16 +
           (v5 == 0x0C) * 32 + (v6 == 1) * 64 + (v7 == 0x12) * 128;
}
