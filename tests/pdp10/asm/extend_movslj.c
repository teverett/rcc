// PDP-10 EXTEND with MOVSLJ (move string left justified): three 7-bit bytes copied
// from one string to another.
// EXPECT_WORDS: 016000000000 000000000000
// EXPECT_AC: AC1 000000000000
unsigned in[1] = {0};
unsigned out[3];
unsigned want[3] = {0406050300000, 0, 0};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        jrst ex_go
        ex_src: dw 0406050300000
        ex_dst: dw 0
        ex_op: movslj 0
        dw 0
        ex_go: movei 1,3
        move 2,ex_ps
        movei 4,3
        move 5,ex_pd
        extend 1,ex_op
        jfcl 0,0
        move 6,ex_dst
        jrst ex_done
        ex_ps: xwd 0440700,ex_src
        ex_pd: xwd 0440700,ex_dst
ex_done:
        movem 06,g_out+0
        movem 01,g_out+1
        movem 04,g_out+2
    }
#endif
    for (i = 0; i < 3; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
