// EXPECT: 1023
// Big-endian loads and stores of every width, sign- and zero-extension, the doubleword pair
// (even register first, at the lower address, on a doubleword-aligned address), reg+reg addressing, and the atomic SWAP and
// LDSTUB.
int buf[6];
int r;
int main() {
#if defined(__SPARC__)
    asm {
        mov 0,%g7
        set g_buf,%g1
        add %g1,7,%g1
        andn %g1,7,%g1
        set 0x8899AABB,%g2
        st %g2,[%g1]
        ldub [%g1],%g3
        cmp %g3,0x88
        bne ls_1
        nop
        or %g7,1,%g7
    ls_1:
        ldsb [%g1],%g3
        cmp %g3,-120
        bne ls_2
        nop
        or %g7,2,%g7
    ls_2:
        lduh [%g1+2],%g3
        set 0xAABB,%g4
        cmp %g3,%g4
        bne ls_3
        nop
        or %g7,4,%g7
    ls_3:
        ldsh [%g1+2],%g3
        set 0xFFFFAABB,%g4
        cmp %g3,%g4
        bne ls_4
        nop
        or %g7,8,%g7
    ls_4:
        stb %g0,[%g1+1]
        mov 0x77,%g3
        sth %g3,[%g1+2]
        ld [%g1],%g3
        set 0x88000077,%g4
        cmp %g3,%g4
        bne ls_5
        nop
        or %g7,16,%g7
    ls_5:
        mov 5,%g2
        mov 9,%g3
        std %g2,[%g1+8]
        ld [%g1+8],%g4
        cmp %g4,5
        bne ls_6
        nop
        ldd [%g1+8],%g4
        cmp %g5,9
        bne ls_6
        nop
        or %g7,32,%g7
    ls_6:
        mov 12,%g2
        ld [%g1+%g2],%g3
        cmp %g3,9
        bne ls_7
        nop
        or %g7,64,%g7
    ls_7:
        mov 33,%g3
        swap [%g1+8],%g3
        cmp %g3,5
        bne ls_8
        nop
        ld [%g1+8],%g3
        cmp %g3,33
        bne ls_8
        nop
        or %g7,128,%g7
    ls_8:
        st %g0,[%g1+4]
        ldstub [%g1+4],%g3
        cmp %g3,0
        bne ls_9
        nop
        ldub [%g1+4],%g3
        cmp %g3,0xFF
        bne ls_9
        nop
        or %g7,256,%g7
    ls_9:
        clr [%g1+12]
        clrh [%g1+8]
        clrb [%g1+10]
        ld [%g1+8],%g3
        cmp %g3,33
        bne ls_10
        nop
        ld [%g1+12],%g3
        tst %g3
        bne ls_10
        nop
        or %g7,512,%g7
    ls_10:
        set g_r,%g1
        st %g7,[%g1]
    }
#endif
    return r;
}
