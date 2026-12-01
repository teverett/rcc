// EXPECT: 15
// SAVE/RESTORE rotate the register window: the caller's %o registers become the new window's
// %i registers, and RESTORE's destination is written in the restored (outer) window. WIM is
// set first so neither the save nor the restore traps; rd %wim reads it back.
int r;
int main() {
#if defined(__SPARC__)
    asm {
        mov 0,%g7
        wr %g0,2,%wim
        nop
        nop
        nop
        rd %wim,%g1
        cmp %g1,2
        bne rw_1
        nop
        or %g7,1,%g7
    rw_1:
        mov 5,%o4
        save %sp,-96,%sp
        add %i4,10,%l5
        mov %l5,%i5
        restore
        cmp %o5,15
        bne rw_2
        nop
        or %g7,2,%g7
    rw_2:
        save %sp,-96,%sp
        mov 41,%l0
        restore %l0,1,%o4
        cmp %o4,42
        bne rw_3
        nop
        or %g7,4,%g7
    rw_3:
        rd %psr,%g1
        save
        rd %psr,%g2
        restore
        sub %g1,%g2,%g3
        and %g3,7,%g3
        cmp %g3,1
        bne rw_4
        nop
        or %g7,8,%g7
    rw_4:
        set g_r,%g1
        st %g7,[%g1]
    }
#endif
    return r;
}
