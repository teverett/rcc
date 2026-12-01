// PDP-10 EXTEND string compares (CMPSL, CMPSE, CMPSLE, CMPSGE, CMPSN, CMPSG skip when
// the condition holds) on "ABC" against "ABD", and MOVSRJ (move string right
// justified, filling on the left).
// EXPECT_WORDS: 001000000000 000000000000 000000000000 002000000000 000000000000 000000000000
// EXPECT_AC: AC1 000000000000
unsigned in[1] = {0};
unsigned out[7];
unsigned want[7] = {0, 0777777777777, 0, 0777777777777, 0, 0777777777777, 0202030200000};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        jrst es_go
        es_a: dw 0406050300000
        es_b: dw 0406050400000
        es_src: dw 0406040000000
        es_dst: dw 0
        es_pa: xwd 0440700,es_a
        es_pb: xwd 0440700,es_b
        es_ps: xwd 0440700,es_src
        es_pd: xwd 0440700,es_dst
        es_cmpsl: cmpsl 0
        dw 0
        dw 0
        es_cmpse: cmpse 0
        dw 0
        dw 0
        es_cmpsle: cmpsle 0
        dw 0
        dw 0
        es_cmpsge: cmpsge 0
        dw 0
        dw 0
        es_cmpsn: cmpsn 0
        dw 0
        dw 0
        es_cmpsg: cmpsg 0
        dw 0
        dw 0
        es_mr: movsrj 0
        dw 040
es_go:
        movei 1,3
        move 2,es_pa
        movei 4,3
        move 5,es_pb
        setzm g_out+0
        extend 1,es_cmpsl
        setom g_out+0
        movei 1,3
        move 2,es_pa
        movei 4,3
        move 5,es_pb
        setzm g_out+1
        extend 1,es_cmpse
        setom g_out+1
        movei 1,3
        move 2,es_pa
        movei 4,3
        move 5,es_pb
        setzm g_out+2
        extend 1,es_cmpsle
        setom g_out+2
        movei 1,3
        move 2,es_pa
        movei 4,3
        move 5,es_pb
        setzm g_out+3
        extend 1,es_cmpsge
        setom g_out+3
        movei 1,3
        move 2,es_pa
        movei 4,3
        move 5,es_pb
        setzm g_out+4
        extend 1,es_cmpsn
        setom g_out+4
        movei 1,3
        move 2,es_pa
        movei 4,3
        move 5,es_pb
        setzm g_out+5
        extend 1,es_cmpsg
        setom g_out+5
        movei 1,2
        move 2,es_ps
        movei 4,3
        move 5,es_pd
        extend 1,es_mr
        jfcl 0,0
        move 6,es_dst
        movem 06,g_out+6
    }
#endif
    for (i = 0; i < 7; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
