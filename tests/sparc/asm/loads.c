// Integer loads (LD/LDUB/LDUH/LDSB/LDSH/LDD/LDSTUB/SWAP) in every addressing form.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0xd002400a 0xd0026004 0xd007b000 0xd0024000 0xd0002fff 0xd0042008
// EXPECT_WORDS: 0xd0006278 0xd00a400a 0xd00a6004 0xd00fb000 0xd00a4000 0xd0082fff
// EXPECT_WORDS: 0xd00c2008 0xd0086278 0xd012400a 0xd0126004 0xd017b000 0xd0124000
// EXPECT_WORDS: 0xd0102fff 0xd0142008 0xd0106278 0xd04a400a 0xd04a6004 0xd04fb000
// EXPECT_WORDS: 0xd04a4000 0xd0482fff 0xd04c2008 0xd0486278 0xd052400a 0xd0526004
// EXPECT_WORDS: 0xd057b000 0xd0524000 0xd0502fff 0xd0542008 0xd0506278 0xd06a400a
// EXPECT_WORDS: 0xd06a6004 0xd06fb000 0xd06a4000 0xd0682fff 0xd06c2008 0xd0686278
// EXPECT_WORDS: 0xd07a400a 0xd07a6004 0xd07fb000 0xd07a4000 0xd0782fff 0xd07c2008
// EXPECT_WORDS: 0xd0786278 0xd41a400a 0xd41a6004 0xd41fb000 0xd41a4000 0xd4182fff
// EXPECT_WORDS: 0xd41c2008 0xd4186278
int main() {
#if defined(__SPARC__)
    asm {
        ld [%o1+%o2],%o0
        ld [%o1+4],%o0
        ld [%i6-4096],%o0
        ld [%o1],%o0
        ld [4095],%o0
        ld [8+%l0],%o0
        ld [%g1+%lo(0x12345678)],%o0
        ldub [%o1+%o2],%o0
        ldub [%o1+4],%o0
        ldub [%i6-4096],%o0
        ldub [%o1],%o0
        ldub [4095],%o0
        ldub [8+%l0],%o0
        ldub [%g1+%lo(0x12345678)],%o0
        lduh [%o1+%o2],%o0
        lduh [%o1+4],%o0
        lduh [%i6-4096],%o0
        lduh [%o1],%o0
        lduh [4095],%o0
        lduh [8+%l0],%o0
        lduh [%g1+%lo(0x12345678)],%o0
        ldsb [%o1+%o2],%o0
        ldsb [%o1+4],%o0
        ldsb [%i6-4096],%o0
        ldsb [%o1],%o0
        ldsb [4095],%o0
        ldsb [8+%l0],%o0
        ldsb [%g1+%lo(0x12345678)],%o0
        ldsh [%o1+%o2],%o0
        ldsh [%o1+4],%o0
        ldsh [%i6-4096],%o0
        ldsh [%o1],%o0
        ldsh [4095],%o0
        ldsh [8+%l0],%o0
        ldsh [%g1+%lo(0x12345678)],%o0
        ldstub [%o1+%o2],%o0
        ldstub [%o1+4],%o0
        ldstub [%i6-4096],%o0
        ldstub [%o1],%o0
        ldstub [4095],%o0
        ldstub [8+%l0],%o0
        ldstub [%g1+%lo(0x12345678)],%o0
        swap [%o1+%o2],%o0
        swap [%o1+4],%o0
        swap [%i6-4096],%o0
        swap [%o1],%o0
        swap [4095],%o0
        swap [8+%l0],%o0
        swap [%g1+%lo(0x12345678)],%o0
        ldd [%o1+%o2],%o2
        ldd [%o1+4],%o2
        ldd [%i6-4096],%o2
        ldd [%o1],%o2
        ldd [4095],%o2
        ldd [8+%l0],%o2
        ldd [%g1+%lo(0x12345678)],%o2
    }
#endif
    return 0;
}
