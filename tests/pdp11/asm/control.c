// PDP-11 program control: JMP through (R), @R, (R)+, @(R)+, -(R), @-(R), X(R), @X(R), @(R),
// @#a, a and @a; JSR PC and JSR R5 with in-line arguments (the handbook's register linkage),
// JSR through a jump table, RTS R3/R5/PC.
// EXPECT_WORDS: 000111
// EXPECT_WORDS: 000121
// EXPECT_WORDS: 000131
// EXPECT_WORDS: 000141
// EXPECT_WORDS: 000151
// EXPECT_WORDS: 004567
// EXPECT_WORDS: 000205
// EXPECT_WORDS: 000203
// EXPECT_REG: r0 000000
int out[8];
int want[8] = {4095, 15, 3, 7, 2, 1, 0, 0};
int jtab[4];
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        clr r4
        mov #j1,r1
        jmp (r1)
        halt
j1:     bis #1,r4
        mov #j2,r1
        jmp @r1
        halt
j2:     bis #2,r4
        mov #j3,r1
        jmp (r1)+
        halt
j3:     bis #4,r4
        mov #j4,g_jtab
        mov #j5,g_jtab+2
        mov #g_jtab,r1
        jmp @(r1)+
        halt
j4:     bis #8,r4
        mov #g_jtab+4,r1
        jmp @-(r1)
        halt
j5:     bis #16,r4
        mov #j6+2,r1
        jmp -(r1)
        halt
j6:     bis #32,r4
        mov #j7-4,r1
        jmp 4(r1)
        halt
j7:     bis #64,r4
        mov #j8,g_jtab+4
        mov #g_jtab,r1
        jmp @4(r1)
        halt
j8:     bis #128,r4
        mov #j9,g_jtab+6
        mov #g_jtab+6,r1
        jmp @(r1)
        halt
j9:     bis #256,r4
        jmp @#j10
        halt
j10:    bis #512,r4
        jmp j11
        halt
j11:    bis #1024,r4
        mov #j12,g_jtab
        jmp @g_jtab
        halt
j12:    bis #2048,r4
        mov r4,g_out
        jsr r5,sub_inline
        dw 7
        dw 8
        mov r1,g_out+2
        clr r2
        jsr r3,sub_r3
        mov r2,g_out+4
        mov #sub_pc,g_jtab
        mov #g_jtab,r1
        clr r2
        jsr pc,@(r1)+
        jsr pc,@#sub_pc
        jsr pc,sub_pc
        jsr pc,@g_jtab
        mov #sub_pc-2,r1
        jsr pc,2(r1)
        mov #sub_pc,r1
        jsr pc,(r1)+
        mov r1,r3
        sub #sub_pc,r3
        mov r3,g_out+8
        mov #g_jtab+2,r1
        jsr pc,@-(r1)
        mov r2,g_out+6
        mov #g_jtab,r1
        mov #sub_pc,g_jtab
        clr r2
        jsr pc,@(r1)
        mov r2,g_out+10
        mov sp,r3
        sub r5,r3
        add #2,r3
        mov r3,g_out+12
        br ctl_done
sub_inline:
        mov (r5)+,r1
        add (r5)+,r1
        rts r5
sub_r3:
        add #3,r2
        rts r3
sub_pc:
        nop
        inc r2
        rts pc
ctl_done:
    }
#endif
    for (i = 0; i < 8; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
