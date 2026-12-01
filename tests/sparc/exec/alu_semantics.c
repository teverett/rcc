// EXPECT: 511
// Integer-unit semantics on a real SPARC V8 core: the addcc/addx carry and subcc/subx borrow
// chains, sra versus srl, signed versus unsigned branches, umul/smul's high word in Y,
// udiv/sdiv's Y:rs1 dividend (seeded through wr %y and its three-instruction delay),
// andn/orn/xnor, taddcc's tag overflow and udivcc's overflow.
int r;
int main() {
#if defined(__SPARC__)
    asm {
        mov 0,%g7
        set -1,%g1
        addcc %g1,1,%g2
        addx %g0,0,%g3
        cmp %g3,1
        bne al_1
        nop
        or %g7,1,%g7
    al_1:
        mov 0,%g1
        subcc %g1,1,%g2
        subx %g0,0,%g3
        cmp %g3,-1
        bne al_2
        nop
        or %g7,2,%g7
    al_2:
        set -16,%g1
        sra %g1,2,%g2
        cmp %g2,-4
        bne al_3
        nop
        srl %g1,28,%g3
        cmp %g3,15
        bne al_3
        nop
        or %g7,4,%g7
    al_3:
        set -1,%g1
        cmp %g1,1
        bg al_4
        nop
        bleu al_4
        nop
        bgu al_4a
        nop
        ba al_4
        nop
    al_4a:
        or %g7,8,%g7
    al_4:
        set -1,%g1
        umul %g1,%g1,%g2
        rd %y,%g3
        cmp %g2,1
        bne al_5
        nop
        cmp %g3,-2
        bne al_5
        nop
        smul %g1,%g1,%g2
        rd %y,%g3
        cmp %g3,0
        bne al_5
        nop
        or %g7,16,%g7
    al_5:
        wr %g0,0,%y
        nop
        nop
        nop
        set 100,%g1
        udiv %g1,7,%g2
        cmp %g2,14
        bne al_6
        nop
        set -100,%g1
        sra %g1,31,%g4
        wr %g4,0,%y
        nop
        nop
        nop
        sdiv %g1,7,%g2
        cmp %g2,-14
        bne al_6
        nop
        or %g7,32,%g7
    al_6:
        set 0xF0,%g1
        andn %g1,0x30,%g2
        cmp %g2,0xC0
        bne al_7
        nop
        orn %g0,0,%g3
        cmp %g3,-1
        bne al_7
        nop
        xnor %g1,%g1,%g4
        cmp %g4,-1
        bne al_7
        nop
        or %g7,64,%g7
    al_7:
        mov 1,%g1
        taddcc %g1,4,%g2
        bvc al_8
        nop
        mov 4,%g1
        taddcc %g1,8,%g2
        bvs al_8
        nop
        or %g7,128,%g7
    al_8:
        wr %g0,1,%y
        nop
        nop
        nop
        udivcc %g0,1,%g2
        bvc al_9
        nop
        cmp %g2,-1
        bne al_9
        nop
        or %g7,256,%g7
    al_9:
        set g_r,%g1
        st %g7,[%g1]
    }
#endif
    return r;
}
