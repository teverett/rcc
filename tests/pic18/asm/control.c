// PIC18 absolute control transfer and the return stack: GOTO, CALL (with and without the FAST
// shadow-register save), RETURN and RETFIE (plain and FAST), PUSH and POP. The skipped block holds
// the forms whose words EXPECT_WORDS checks (from tests/isa/pic18.txt); the rest runs on gpsim, and
// each check in main() contributes one result bit.
// EXPECT_WORDS: 0xEC00 0xF000 0xED23 0xF001 0xECFF 0xF01F 0xEDFF 0xFFFF 0xEF00 0xF000 0xEF23 0xF001 0xEFFF 0xFFFF 0x0012 0x0013 0x0012 0x0013 0x0010 0x0011 0x0010 0x0011 0x0005 0x0006
// EXPECT: 255
unsigned char v0, v1, v2, v3, v4, v5, v6, v7, v8;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        call 0x0
        call 0x123, fast
        call 0x1fff, 0
        call 0xfffff, 1
        goto 0x0
        goto 0x123
        goto 0xfffff
        return
        return fast
        return 0
        return 1
        retfie
        retfie fast
        retfie 0
        retfie 1
        push
        pop
skip:
        call sub1
        movlw 0x33
        call sub2, fast
        movwf g_v1
        movlw 0x33
        call sub3, fast
        movwf g_v2
        call sub4
        clrf g_v3
        btfsc INTCON, 7
        incf g_v3, f
        bcf INTCON, 7
        movlw 0x44
        call sub5, 1
        movwf g_v4
        bcf INTCON, 7
        movf STKPTR, w
        andlw 0x1F
        movwf g_v5
        push
        movf STKPTR, w
        andlw 0x1F
        movwf g_v6
        pop
        movf STKPTR, w
        andlw 0x1F
        movwf g_v7
        clrf g_v8
        goto g1
        bsf g_v8, 0
g1:
        bsf g_v8, 1
        goto done
sub1:
        movlw 7
        movwf g_v0
        return 0
sub2:
        movlw 0x99
        return fast
sub3:
        movlw 0x99
        return
sub4:
        retfie
sub5:
        movlw 0x11
        retfie fast
done:
    }
#endif
    return (v0 == 7) + (v1 == 0x33) * 2 + (v2 == 0x99) * 4 + (v3 == 1) * 8 + (v4 == 0x44) * 16 +
           (v6 == v5 + 1) * 32 + (v7 == v5) * 64 + (v8 == 2) * 128;
}
