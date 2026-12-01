// EXPECT: 255
// The manual's synthetic instructions behave as their expansions: set in all three sizes,
// not/neg, inc/dec and their cc forms, btst/bset/bclr/btog, mov, and call/jmp through a
// register.
int r;
int main() {
#if defined(__SPARC__)
    asm {
        mov 0,%g7
        set 0x12346000,%g1
        set 0x12345678,%g2
        set -5,%g3
        sub %g2,%g1,%g4
        set 0xFFFFF678,%g5
        cmp %g4,%g5
        bne sy_1
        nop
        cmp %g3,-5
        bne sy_1
        nop
        or %g7,1,%g7
    sy_1:
        mov 7,%g1
        not %g1,%g2
        neg %g1,%g3
        add %g2,1,%g2
        cmp %g2,%g3
        bne sy_2
        nop
        not %g2
        neg %g2
        cmp %g2,-6
        bne sy_2
        nop
        or %g7,2,%g7
    sy_2:
        mov 1,%g1
        deccc %g1
        bne sy_3
        nop
        inc 5,%g1
        dec %g1
        inccc %g1
        cmp %g1,5
        bne sy_3
        nop
        or %g7,4,%g7
    sy_3:
        mov 0,%g1
        bset 0x30,%g1
        bclr 0x10,%g1
        btog 3,%g1
        btst 0x20,%g1
        be sy_4
        nop
        cmp %g1,0x23
        bne sy_4
        nop
        or %g7,8,%g7
    sy_4:
        clr %g1
        tst %g1
        bne sy_5
        nop
        or %g7,16,%g7
    sy_5:
        set sy_fn,%g1
        call %g1
        nop
        cmp %g2,77
        bne sy_6
        nop
        or %g7,32,%g7
        ba sy_6
        nop
    sy_fn:
        retl
        mov 77,%g2
    sy_6:
        set sy_7,%g1
        jmp %g1
        nop
        ba sy_8
        nop
    sy_7:
        or %g7,64,%g7
    sy_8:
        set sy_9,%g1
        jmpl %g1+8,%g5
        nop
    sy_9:
        or %g7,0x400,%g7
        or %g7,0x800,%g7
        or %g7,128,%g7
        set g_r,%g1
        st %g7,[%g1]
    }
#endif
    return r;
}
