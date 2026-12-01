// PIC16 indirect addressing: FSR (file 4) holds an address and INDF (file 0) reads/writes the
// register it points at, here summing a C array through a pointer walk.
// EXPECT_WORDS: 0x0084 0x0800 0x0780 0x0A84 0x0180
// EXPECT: 60
char a[3] = {10, 20, 30};
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        movwf FSR
        movf INDF, w
        addwf INDF, f
        incf FSR, f
        clrf INDF
skip:
        clrf g_r
        clrf g_r+1
        movlw g_a
        movwf FSR
        movf INDF, w
        incf FSR, f
        addwf INDF, w
        incf FSR, f
        addwf INDF, w
        movwf g_r
        movlw g_a
        movwf FSR
        clrf INDF
    }
#endif
    return r + a[0];
}
