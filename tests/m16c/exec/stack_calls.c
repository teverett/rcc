// EXPECT: 1138
// PUSHM/POPM, JSR.W/RTS, JSRI.A through A1A0 (MOVA of a label), PUSHA: 11 + 22, +100 in one
// subroutine, +1000 in another, + the address SB+5 = 5 that PUSHA pushed.
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w 11,r0
        mov.w 22,r1
        pushm r0,r1
        mov.w 0,r0
        mov.w 0,r1
        popm r0,r1
        add.w r1,r0
        jsr.w Lsub
        mova Lsub2,a0
        mov.w 0,a1
        jsri.a a1a0
        ldc 0,sb
        pusha [sb+5]
        pop.w r1
        add.w r1,r0
        jmp Ldone
    Lsub:
        add.w 100,r0
        rts
    Lsub2:
        add.w 1000,r0
        rts
    Ldone:
        mov.w r0,g_result
    }
#endif
    return result;
}
