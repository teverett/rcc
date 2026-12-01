// PIC16 machine-control instructions: NOP, CLRWDT, SLEEP, RETFIE, and the PIC16C5X-compatible
// OPTION (W -> OPTION_REG) and TRIS f (W -> TRISA/TRISB/TRISC), read back through bank 1 by
// setting STATUS<RP0>. RETFIE returns from a CALL and sets INTCON<GIE>.
// EXPECT_WORDS: 0x0000 0x0064 0x0063 0x0009 0x0062 0x0065 0x0066 0x0067
// EXPECT: 7823
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        nop
        clrwdt
        sleep
        retfie
        option
        tris 5
        tris 6
        tris 7
skip:
        nop
        clrwdt
        bsf STATUS, 5
        movlw 0x0F
        movwf 0x05
        bcf STATUS, 5
        movlw 0x87
        option
        movlw 0xA5
        tris 6
        call isr
        bsf STATUS, 5
        movf 0x05, w
        bcf STATUS, 5
        movwf g_r
        btfsc INTCON, 7
        bsf g_r, 7
        bcf INTCON, 7
        bsf STATUS, 5
        movf 0x06, w
        bcf STATUS, 5
        movwf g_r+1
        bsf STATUS, 5
        movf 0x01, w
        bcf STATUS, 5
        subwf g_r+1, f
        goto done
isr:
        retfie
done:
    }
#endif
    return r;
}
