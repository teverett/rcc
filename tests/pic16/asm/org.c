// `org` inside an asm block moves the code address: the code after it really sits at word
// 0x200, so GOTO's target (0x2A00 = GOTO 0x200) is where execution continues.
// EXPECT_WORDS: 0x2A00
// EXPECT: 7
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto there
        org 0x200
there:
        movlw 7
        movwf g_r
        clrf g_r+1
    }
#endif
    return r;
}
