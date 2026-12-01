// Integer stores (ST/STB/STH/STD and the stub/stsb/stuh/stsh synonyms) in every addressing form.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0xd022400a 0xd0226004 0xd027b000 0xd0224000 0xd0202fff 0xd0242008
// EXPECT_WORDS: 0xd0206278 0xd02a400a 0xd02a6004 0xd02fb000 0xd02a4000 0xd0282fff
// EXPECT_WORDS: 0xd02c2008 0xd0286278 0xd032400a 0xd0326004 0xd037b000 0xd0324000
// EXPECT_WORDS: 0xd0302fff 0xd0342008 0xd0306278 0xe83a400a 0xe83a6004 0xe83fb000
// EXPECT_WORDS: 0xe83a4000 0xe8382fff 0xe83c2008 0xe8386278 0xd02a6004 0xd02a6004
// EXPECT_WORDS: 0xd0326004 0xd0326004
int main() {
#if defined(__SPARC__)
    asm {
        st %o0,[%o1+%o2]
        st %o0,[%o1+4]
        st %o0,[%i6-4096]
        st %o0,[%o1]
        st %o0,[4095]
        st %o0,[8+%l0]
        st %o0,[%g1+%lo(0x12345678)]
        stb %o0,[%o1+%o2]
        stb %o0,[%o1+4]
        stb %o0,[%i6-4096]
        stb %o0,[%o1]
        stb %o0,[4095]
        stb %o0,[8+%l0]
        stb %o0,[%g1+%lo(0x12345678)]
        sth %o0,[%o1+%o2]
        sth %o0,[%o1+4]
        sth %o0,[%i6-4096]
        sth %o0,[%o1]
        sth %o0,[4095]
        sth %o0,[8+%l0]
        sth %o0,[%g1+%lo(0x12345678)]
        std %l4,[%o1+%o2]
        std %l4,[%o1+4]
        std %l4,[%i6-4096]
        std %l4,[%o1]
        std %l4,[4095]
        std %l4,[8+%l0]
        std %l4,[%g1+%lo(0x12345678)]
        stub %o0,[%o1+4]
        stsb %o0,[%o1+4]
        stuh %o0,[%o1+4]
        stsh %o0,[%o1+4]
    }
#endif
    return 0;
}
