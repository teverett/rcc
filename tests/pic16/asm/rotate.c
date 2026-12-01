// PIC16 RLF/RRF (rotate through STATUS<C>), both destinations.
// EXPECT_WORDS: 0x0D25 0x0DA5 0x0C25 0x0CA5 0x0D00 0x0DFF 0x0C00 0x0CFF
// EXPECT: 449
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        rlf 0x25, w
        rlf 0x25, f
        rrf 0x25, w
        rrf 0x25, f
        rlf 0x00, w
        rlf 0x7f, f
        rrf 0x00, w
        rrf 0x7f, f
skip:
        movlw 0xC1
        movwf g_r
        clrf g_r+1
        bcf STATUS, 0
        rlf g_r, f
        rlf g_r+1, f
        bsf STATUS, 0
        rrf g_r, w
        movwf g_r
    }
#endif
    return r;
}
