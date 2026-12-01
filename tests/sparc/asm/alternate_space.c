// Alternate-space loads and stores (privileged; rcc writes the ASI as its own operand).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0xd082440a 0xc2865fe0 0xd08a440a 0xc28e5fe0 0xd092440a 0xc2965fe0
// EXPECT_WORDS: 0xd0ca440a 0xc2ce5fe0 0xd0d2440a 0xc2d65fe0 0xd0ea440a 0xc2ee5fe0
// EXPECT_WORDS: 0xd0fa440a 0xc2fe5fe0 0xd89a408a 0xd0a2440a 0xc2a65fe0 0xd0aa440a
// EXPECT_WORDS: 0xc2ae5fe0 0xd0b2440a 0xc2b65fe0 0xd0aa4120 0xd0aa4120 0xd0b24120
// EXPECT_WORDS: 0xd0b24120 0xd4ba408a
int main() {
#if defined(__SPARC__)
    asm {
        lda [%o1+%o2],0x20,%o0
        lda [%i1],255,%g1
        lduba [%o1+%o2],0x20,%o0
        lduba [%i1],255,%g1
        lduha [%o1+%o2],0x20,%o0
        lduha [%i1],255,%g1
        ldsba [%o1+%o2],0x20,%o0
        ldsba [%i1],255,%g1
        ldsha [%o1+%o2],0x20,%o0
        ldsha [%i1],255,%g1
        ldstuba [%o1+%o2],0x20,%o0
        ldstuba [%i1],255,%g1
        swapa [%o1+%o2],0x20,%o0
        swapa [%i1],255,%g1
        ldda [%o1+%o2],4,%o4
        sta %o0,[%o1+%o2],0x20
        sta %g1,[%i1],255
        stba %o0,[%o1+%o2],0x20
        stba %g1,[%i1],255
        stha %o0,[%o1+%o2],0x20
        stha %g1,[%i1],255
        stuba %o0,[%o1],9
        stsba %o0,[%o1],9
        stuha %o0,[%o1],9
        stsha %o0,[%o1],9
        stda %o2,[%o1+%o2],4
    }
#endif
    return 0;
}
