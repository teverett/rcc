// CALL (label and register address), JMPL, jmp/ret/retl, RETT, FLUSH and STBAR.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x40000002 0x01000000 0x01000000 0x7fffffff 0x01000000 0x9fc20000
// EXPECT_WORDS: 0x01000000 0x9fc22004 0x01000000 0x81c22008 0x01000000 0x9fc20009
// EXPECT_WORDS: 0x01000000 0xa5c74000 0x01000000 0x81c02004 0x01000000 0x81c24000
// EXPECT_WORDS: 0x01000000 0x81c2600c 0x01000000 0x81c7e008 0x01000000 0x81c3e008
// EXPECT_WORDS: 0x01000000 0x81cfe008 0x01000000 0x81cc4012 0x01000000 0x81da6004
// EXPECT_WORDS: 0x81da400a 0x81da4000 0x8143c000
int main() {
#if defined(__SPARC__)
    asm {
        call con_1
        nop
    con_1:
    con_2:
        nop
        call con_2
        nop
        call %o0
        nop
        call %o0+4
        nop
        jmpl %o0+8,%g0
        nop
        jmpl %o0+%o1,%o7
        nop
        jmpl %i5,%l2
        nop
        jmpl 4,%g0
        nop
        jmp %o1
        nop
        jmp %o1+12
        nop
        ret
        nop
        retl
        nop
        rett %i7+8
        nop
        rett %l1+%l2
        nop
        flush %o1+4
        flush %o1+%o2
        flush %o1
        stbar
    }
#endif
    return 0;
}
