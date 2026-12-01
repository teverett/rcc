// PIC16 CALL/GOTO (11-bit word address), RETURN and RETLW, used through a lookup subroutine
// that returns a literal in W.
// EXPECT_WORDS: 0x2000 0x2123 0x27FF 0x2800 0x2923 0x2FFF 0x0008 0x3400 0x34FF 0x3463
// EXPECT: 1283
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        call 0
        call 0x123
        call 0x7ff
        goto 0
        goto 0x123
        goto 0x7ff
        return
        retlw 0
        retlw 255
        retlw 99
skip:
        movlw 1
        call pick
        movwf g_r
        movlw 2
        call pick
        movwf g_r+1
        call bump
        goto done
pick:
        addlw -1
        btfsc STATUS, 2
        retlw 3
        retlw 4
bump:
        incf g_r+1, f
        return
done:
    }
#endif
    return r;
}
