// `org` in an asm block moves where the following code lands: the code after `org 0x1000` sits
// at word 0x1000 (byte address 0x2000, read back with the codegen's MOVLWCL/MOVLWCH pseudo-ops),
// the gap is filled with 0xFFFF, and the program still runs through it. The image must contain
// EXPECT_WORDS (GOTO 0x1000, then MOVLW 0x00, MOVWF g_r at the new address); on gpsim, main returns
// the byte address plus 0x2A written there.
// EXPECT_WORDS: 0xFFFF 0xFFFF 0x0E00 0x6E54
// EXPECT: 8234
int r;
int main() {
#if defined(__PIC18__)
    asm {
        goto past
        org 0x1000
past:
        movlwcl past
        movwf g_r
        movlwch past
        movwf g_r+1
        movlw 0x2A
        addwf g_r, f
    }
#endif
    return r;
}
