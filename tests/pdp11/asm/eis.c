// PDP-11/70 EIS and related instructions: MUL (even register: 32-bit product in R,R+1; odd:
// low word only), DIV (quotient truncated toward zero, remainder signed like the dividend, V
// and C on a zero divisor), ASH, ASHC (odd register rotates), XOR, SOB and MARK (the handbook's
// stack-cleanup sequence: RTS R5 runs the MARK N word left on the stack).
// EXPECT_WORDS: 070027 177470
// EXPECT_WORDS: 071027 000007
// EXPECT_WORDS: 072227 000005
// EXPECT_WORDS: 073327 177777
// EXPECT_WORDS: 074167
// EXPECT_WORDS: 077103
// EXPECT_WORDS: 000205
// EXPECT_WORDS: 006402
// EXPECT_REG: r0 000000
int out[20];
int want[20] = {-1, 5536, 42, 14, 2, -14, -2, 3, 32, -8, 1, 0, -32768, 0x0FF0, 15, 0, 1234, 2, 2, 0};
int x;
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        mov #300,r0
        mul #-200,r0
        mov r0,g_out
        mov r1,g_out+2
        mov #7,r3
        mul #6,r3
        mov r3,g_out+4
        clr r0
        mov #100,r1
        div #7,r0
        mov r0,g_out+6
        mov r1,g_out+8
        mov #-100,r1
        sxt r0
        div #7,r0
        mov r0,g_out+10
        mov r1,g_out+12
        clr r0
        mov #5,r1
        clr r2
        div r2,r0
        mov @#0177776,r1
        bic #0177774,r1
        mov r1,g_out+14
        mov #1,r2
        ash #5,r2
        mov r2,g_out+16
        mov #-64,r2
        ash #-3,r2
        mov r2,g_out+18
        clr r2
        mov #1,r3
        ashc #16,r2
        mov r2,g_out+20
        mov r3,g_out+22
        mov #1,r3
        ashc #-1,r3
        mov r3,g_out+24
        mov #0x0F0F,r1
        mov #0x00FF,g_x
        xor r1,g_x
        mov g_x,g_out+26
        mov #5,r1
        clr r2
eis_loop:
        add #3,r2
        sob r1,eis_loop
        mov r2,g_out+28
        mov r1,g_out+30
        mov r5,-(sp)
        mov #1234,-(sp)
        mov #2,-(sp)
        mov eis_markw,-(sp)
        mov sp,r5
        jsr pc,eis_sub
        mov r0,g_out+34
        br eis_done
eis_markw:
        mark 2
eis_sub:
        mov 4(r5),g_out+32
        mov 2(r5),r0
        rts r5
eis_done:
        mov r5,r1
        sub sp,r1
        mov r1,g_out+36
    }
#endif
    for (i = 0; i < 20; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
