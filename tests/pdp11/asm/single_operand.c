// PDP-11 single-operand instructions (CLR, COM, INC, DEC, NEG, ADC, SBC, TST, ROR, ROL, ASR,
// ASL, their byte forms, SWAB and SXT) across the addressing modes; TST/TSTB condition codes are
// read back from the PSW at 0177776.
// EXPECT_WORDS: 005022
// EXPECT_WORDS: 005112
// EXPECT_WORDS: 005237
// EXPECT_WORDS: 005433
// EXPECT_WORDS: 006344
// EXPECT_WORDS: 000301
// EXPECT_WORDS: 006701
// EXPECT_REG: r0 000000
int buf[8] = {1, 2, 3, 4, 5, 6, 7, 8};
int bp[2];
int w[12];
int out[16];
int want[16] = {0, -3, 4, 3, 32765, 13, 3, 16, 10, 8, 0x3412, -1, 8, 4, 0, 0};
int wantw[12] = {0x1200, 0xED34, 0x1235, 0x1233, 0x12CC, 0x1235, 0x1233, 0x121A, 0x1269, 0x12DA, 0x1268, 0x12FF};
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        mov #g_buf+8,g_bp
        mov #g_buf+10,g_bp+2
        mov #g_buf,r2
        clr (r2)+
        com (r2)
        inc @#g_buf+4
        dec g_buf+6
        mov #g_bp,r3
        neg @(r3)+
        mov #g_buf+16,r4
        asl -(r4)
        asr -2(r4)
        clc
        ror @-(r3)
        rol @2(r3)
        mov #g_buf,r2
        mov #g_out,r1
        mov (r2)+,(r1)+
        mov (r2)+,(r1)+
        mov (r2)+,(r1)+
        mov (r2)+,(r1)+
        mov (r2)+,(r1)+
        mov (r2)+,(r1)+
        mov (r2)+,(r1)+
        mov (r2)+,(r1)+
        mov #9,g_out+16
        sec
        adc g_out+16
        mov #9,g_out+18
        sec
        sbc g_out+18
        mov #0x1234,r1
        swab r1
        mov r1,g_out+20
        sen
        sxt r1
        mov r1,g_out+22
        mov #-7,r1
        tst r1
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+24
        clrb g_out+26
        tstb g_out+26
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+26
        mov #g_w,r2
        mov #12,r3
wfill:
        mov #0x1234,(r2)+
        dec r3
        bne wfill
        clrb g_w
        comb g_w+3
        incb g_w+4
        decb g_w+6
        negb g_w+8
        sec
        adcb g_w+10
        sec
        sbcb g_w+12
        mov #g_w+14,r2
        clc
        rorb (r2)
        sec
        rolb @#g_w+16
        asrb g_w+18
        mov #0x12B4,g_w+18
        asrb g_w+18
        aslb g_w+20
        mov #0x1280,g_w+22
        movb #0xFF,g_w+22
    }
#endif
    for (i = 0; i < 16; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    for (i = 0; i < 12; i++) {
        if (w[i] != wantw[i]) return i + 101;
    }
    return 0;
}
