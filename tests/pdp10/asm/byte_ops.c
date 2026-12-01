// PDP-10 byte instructions LDB, DPB, ILDB, IDPB, IBP and ADJBP on 6-bit bytes; pointer
// words are checked half by half, the address relative to its label.
// EXPECT_WORDS: 554100000001 550140000001
// EXPECT_AC: AC1 000000000000
unsigned in[1] = {0};
unsigned out[10];
unsigned want[10] = {034, 056, 0220600, 07700000000, 07700000045, 0220600, 0360600, 0, 0140600, 0};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        jrst by_go
        by_data: dw 0123456701234
        by_dst: dw 0
        by_p1: xwd 0300600,by_data
        by_p2: xwd 0300600,by_data
        by_p3: xwd 0060600,by_dst
        by_p4: xwd 0300600,by_dst
        by_p5: xwd 0000600,by_data
        by_go: ldb 1,by_p1
        movem 01,g_out+0
        ildb 1,by_p2
        movem 01,g_out+1
        hlrz 1,by_p2
        movem 01,g_out+2
        movei 1,077
        dpb 1,by_p4
        move 1,by_dst
        movem 01,g_out+3
        movei 1,045
        idpb 1,by_p3
        move 1,by_dst
        movem 01,g_out+4
        ibp by_p1
        hlrz 1,by_p1
        movem 01,g_out+5
        ibp 0,by_p5
        hlrz 1,by_p5
        hrrz 2,by_p5
        subi 2,by_data+1
        movem 01,g_out+6
        movem 02,g_out+7
        movei 1,2
        adjbp 1,by_p4
        hlrz 2,1
        hrrz 3,1
        subi 3,by_dst
        movem 02,g_out+8
        movem 03,g_out+9
    }
#endif
    for (i = 0; i < 10; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
