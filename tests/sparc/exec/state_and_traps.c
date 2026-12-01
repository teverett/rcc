// EXPECT: 63
// State registers and non-taken traps: rd %psr sees supervisor mode, a Ticc whose condition is
// false behaves like a nop (a taken trap here would halt the CPU, since traps are disabled),
// the Y register round-trips through wr/rd and the mov synonyms, %tbr keeps its trap base
// address, and stbar/flush execute.
int r;
int main() {
#if defined(__SPARC__)
    asm {
        mov 0,%g7
        rd %psr,%g1
        btst 0x80,%g1
        be st_1
        nop
        or %g7,1,%g7
    st_1:
        tn 5
        cmp %g0,1
        te 3
        tvs %g1+2
        tgu 4
        or %g7,2,%g7
        set 0x12345678,%g1
        wr %g1,0,%y
        nop
        nop
        nop
        rd %y,%g2
        cmp %g1,%g2
        bne st_3
        nop
        or %g7,4,%g7
    st_3:
        mov 99,%y
        nop
        nop
        nop
        mov %y,%g2
        cmp %g2,99
        bne st_4
        nop
        or %g7,8,%g7
    st_4:
        set 0x5000,%g1
        wr %g1,0,%tbr
        nop
        nop
        nop
        rd %tbr,%g2
        srl %g2,12,%g2
        cmp %g2,5
        bne st_5
        nop
        or %g7,16,%g7
    st_5:
        stbar
        set g_r,%g1
        flush %g1
        or %g7,32,%g7
        st %g7,[%g1]
    }
#endif
    return r;
}
