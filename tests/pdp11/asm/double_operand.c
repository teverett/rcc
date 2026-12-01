// PDP-11 double-operand instructions (MOV, MOVB, CMP, CMPB, BIT, BITB, BIC, BICB, BIS, BISB,
// ADD, SUB) through every addressing mode: R, (R), @R, (R)+, @(R)+, -(R), @-(R), X(R), @X(R),
// @(R), #n, @#a, a (PC relative), @a, (PC)+ and X(PC), as sources and as destinations. CMP/BIT
// results are read back from the PSW at 0177776.
// EXPECT_WORDS: 012201
// EXPECT_WORDS: 013301
// EXPECT_WORDS: 015301
// EXPECT_WORDS: 112701 177776
// EXPECT_WORDS: 022727 000005 000007
// EXPECT_REG: r0 000000
int tab[4] = {10, 20, 30, 40};
int ptrs[2];
int ptrs2[2];
int out[48];
int want[48] = {10, 10, 10, 20, 20, 40, 10, 20, 40, 40, 20, 40, -5, 30, 40, 20,
                101, 102, 103, 105, 107, 0, 106, 112, 111, 113, 114, 115, 116, 117, 35, 10,
                50, 4078, 575, -2, 4728, 120, 9, 2, 5, 8, 0, 0, 0, 0, 0, 0};
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        mov #g_tab+2,g_ptrs
        mov #g_tab+6,g_ptrs+2
        mov #g_out+46,g_ptrs2
        mov #g_out+48,g_ptrs2+2
        mov #g_tab,r2
        mov #g_ptrs,r3
        mov (r2),g_out
        mov @r2,g_out+2
        mov (r2)+,g_out+4
        mov (r2)+,g_out+6
        mov -(r2),g_out+8
        mov 4(r2),g_out+10
        mov -2(r2),g_out+12
        mov @(r3)+,g_out+14
        mov @(r3)+,g_out+16
        mov @-(r3),g_out+18
        mov @-2(r3),g_out+20
        mov @(r3),g_out+22
        mov #-5,g_out+24
        mov @#g_tab+4,g_out+26
        mov g_tab+6,g_out+28
        mov @g_ptrs,g_out+30
        mov #g_out+32,r2
        mov #101,(r2)
        mov #102,@#g_out+34
        mov #g_out+36,r2
        mov #103,(r2)+
        mov #104,(r2)+
        mov #105,-(r2)
        mov #g_out+42,r2
        mov #106,2(r2)
        mov #107,-2(r2)
        mov #g_ptrs2,r3
        mov #108,@(r3)+
        mov #109,@(r3)
        mov #110,@-(r3)
        mov #111,@2(r3)
        mov #112,@g_ptrs2
        mov #113,g_out+50
        mov #114,r1
        mov r1,g_out+52
        mov #115,-(sp)
        mov (sp)+,g_out+54
        mov (pc)+,r1
        dw 116
        mov r1,g_out+56
        mov 2(pc),r1
        br dbl_over
        dw 117
dbl_over:
        mov r1,g_out+58
        mov #g_tab,r2
        mov #5,r1
        add (r2)+,r1
        add @#g_tab+2,r1
        mov r1,g_out+60
        mov #7,g_out+62
        add #3,g_out+62
        mov #100,g_out+64
        sub g_tab,g_out+64
        mov #g_tab+8,r2
        sub -(r2),g_out+64
        mov #0x00F0,g_out+66
        bis #0x0F0F,g_out+66
        bic #0x0011,g_out+66
        mov #0x1234,g_out+68
        bisb #0x0F,g_out+68
        bicb #0x30,g_out+69
        movb #-2,r1
        mov r1,g_out+70
        mov #0x5678,g_out+72
        movb #0x12,g_out+73
        movb g_out+72,r1
        mov r1,g_out+74
        cmp #5,#7
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+76
        cmpb #0x80,#1
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+78
        sec
        bit #0x8000,g_tab
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+80
        clc
        bitb #0x80,#0x80
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+82
        mov #g_tab,r2
        mov (r2)+,r1
        mov #g_ptrs+4,r3
        mov @-(r3),r1
        mov #g_ptrs,r3
        mov @(r3)+,r1
    }
#endif
    for (i = 0; i < 48; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
