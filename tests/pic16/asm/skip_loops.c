// PIC16 DECFSZ/INCFSZ: decrement/increment f and skip the next instruction on zero.
// EXPECT_WORDS: 0x0B25 0x0BA5 0x0F25 0x0FA5 0x0B7F 0x0F00
// EXPECT: 1290
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        decfsz 0x25, w
        decfsz 0x25, f
        incfsz 0x25, w
        incfsz 0x25, f
        decfsz 0x7f, w
        incfsz 0x00, w
skip:
        clrf g_r
        clrf g_r+1
        movlw 10
        movwf g_r+1
count:
        incf g_r, f
        decfsz g_r+1, f
        goto count
        movlw 0xFC
        movwf g_r+1
up:
        incfsz g_r+1, f
        goto up
        movlw 4
        movwf g_r+1
        decfsz g_r+1, w
        incf g_r+1, f
    }
#endif
    return r;
}
