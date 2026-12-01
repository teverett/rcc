// PDP-10 program control: PUSH, POP, PUSHJ, POPJ, JSR, JSP, JSA, JRA, XCT, AOBJN, AOBJP,
// JRST, PORTAL, JRSTF, XJRSTF, SFM, and the JFCL flag tests JOV, JCRY0, JCRY1, JCRY, JFOV.
// The block keeps its own stack in g_stk; addresses are checked relative to their labels.
// EXPECT_WORDS: 262240000002 262240000003
// EXPECT_WORDS: 400500000000
// EXPECT_WORDS: 255000000000
// EXPECT_AC: AC1 000000000000
unsigned in[8] = {0777776000005, 0777777000006, 0777777000006, 0777776000005, 0377777777777, 0777777777777, 0377777777777, 0377777777777};
unsigned out[37];
unsigned want[37] = {026, 013, 0, 077, 0, 01, 0, 02, 0, 03, 04444, 04444, 0123, 0, 0777777000006, 0777777777777, 07, 0, 07, 0777777777777, 0777777000006, 0, 0, 0, 0, 0500000, 0, 0777777777777, 0777777777777, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0, 0777777777777, 0777777777777};
unsigned stk[16];
int main() {
    int i;
    stk[0] = 0;
#if defined(__PDP10__)
    asm {
        jrst pc_go
        pc_sub: movei 6,077
        popj 5,0
        pc_jsr: dw 0
        movei 7,1
        jrst i pc_jsr
        pc_jsp: movei 010,2
        jrst (011)
        pc_jsa: dw 0
        movei 012,3
        jra 013,(013)
        pc_xct: movei 1,0123
        pc_jrf: xwd 0,pc_after_jrstf
        pc_xjf: dw 0
        dw pc_after_xjrstf
        pc_flags: dw 0
        pc_go: movei 5,g_stk-1
        movei 1,11
        push 5,1
        movei 1,22
        push 5,1
        pop 5,2
        pop 5,3
        movem 02,g_out+0
        movem 03,g_out+1
        subi 5,g_stk-1
        movem 05,g_out+2
        movei 5,g_stk-1
        setz 6,0
        pushj 5,pc_sub
        movem 06,g_out+3
        subi 5,g_stk-1
        movem 05,g_out+4
        setz 7,0
        jsr pc_jsr
        pc_r1: hrrz 1,pc_jsr
        subi 1,pc_r1
        movem 07,g_out+5
        movem 01,g_out+6
        setz 010,0
        jsp 011,pc_jsp
        pc_r2: hrrz 011,011
        subi 011,pc_r2
        movem 010,g_out+7
        movem 011,g_out+8
        movei 013,04444
        setz 012,0
        jsa 013,pc_jsa
        move 1,pc_jsa
        movem 012,g_out+9
        movem 013,g_out+10
        movem 01,g_out+11
        setz 1,0
        xct pc_xct
        movem 01,g_out+12
        move 01,g_in+0
        setzm g_out+13
        aobjn 01,progra1
        setom g_out+13
progra1:
        movem 01,g_out+14
        move 01,g_in+1
        setzm g_out+15
        aobjn 01,progra2
        setom g_out+15
progra2:
        movem 01,g_out+16
        move 01,g_in+2
        setzm g_out+17
        aobjp 01,progra3
        setom g_out+17
progra3:
        movem 01,g_out+18
        move 01,g_in+3
        setzm g_out+19
        aobjp 01,progra4
        setom g_out+19
progra4:
        movem 01,g_out+20
        setzm g_out+21
        jrst pc_j1
        setom g_out+21
pc_j1:
        setzm g_out+22
        portal pc_j2
        setom g_out+22
pc_j2:
        setzm g_out+23
        jrstf i pc_jrf
        setom g_out+23
pc_after_jrstf:
        setzm g_out+24
        xjrstf pc_xjf
        setom g_out+24
pc_after_xjrstf:
        move 01,g_in+4
        jfcl 017,pc_j3
        pc_j3: addi 1,1
        sfm pc_flags
        hlrz 2,pc_flags
        andi 2,0700000
        movem 02,g_out+25
        setzm g_out+26
        jov progra5
        setom g_out+26
progra5:
        setzm g_out+27
        jov progra6
        setom g_out+27
progra6:
        setzm g_out+28
        jcry0 progra7
        setom g_out+28
progra7:
        setzm g_out+29
        jcry1 progra8
        setom g_out+29
progra8:
        setzm g_out+30
        jcry1 progra9
        setom g_out+30
progra9:
        move 01,g_in+5
        addi 1,1
        setzm g_out+31
        jcry progra10
        setom g_out+31
progra10:
        setzm g_out+32
        jcry0 progra11
        setom g_out+32
progra11:
        setzm g_out+33
        jov progra12
        setom g_out+33
progra12:
        move 01,g_in+6
        move 03,g_in+7
        fmp 1,3
        setzm g_out+34
        jfov progra13
        setom g_out+34
progra13:
        setzm g_out+35
        jfov progra14
        setom g_out+35
progra14:
        jfcl 017,pc_j4
pc_j4:
        setzm g_out+36
        jfcl 0,0
        setom g_out+36
    }
#endif
    for (i = 0; i < 37; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
