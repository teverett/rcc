// EXPECT: 63
// Delay-slot semantics: a taken branch runs its delay slot; `ba,a` annuls it; a conditional
// branch with ,a runs the slot only when taken; without ,a a not-taken branch still runs it;
// a call's delay slot runs before the callee, and retl's before the return.
int r;
int main() {
#if defined(__SPARC__)
    asm {
        mov 0,%g7
        ba ds_1
        or %g7,1,%g7
        or %g7,0x100,%g7
    ds_1:
        ba,a ds_2
        or %g7,0x200,%g7
    ds_2:
        or %g7,2,%g7
        cmp %g0,0
        be,a ds_3
        or %g7,4,%g7
        or %g7,0x400,%g7
    ds_3:
        cmp %g0,0
        bne,a ds_4
        or %g7,0x800,%g7
        or %g7,8,%g7
    ds_4:
        cmp %g0,0
        bne ds_5
        or %g7,16,%g7
    ds_5:
        ba ds_start
        nop
    ds_double:
        retl
        add %g1,%g1,%g1
    ds_start:
        mov 1,%g1
        call ds_double
        mov 21,%g1
        cmp %g1,42
        bne ds_6
        nop
        or %g7,32,%g7
    ds_6:
        set g_r,%g1
        st %g7,[%g1]
    }
#endif
    return r;
}
