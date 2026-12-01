// Floating-point loads and stores: LDF/LDDF/LDFSR, STF/STDF/STFSR/STDFQ.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0xc7026004 0xff02400a 0xc51a6008 0xfd1a400a 0xc10a4000 0xc10a400a
// EXPECT_WORDS: 0xc7226004 0xff22400a 0xc53a6008 0xfd3a400a 0xc12a4000 0xc12a6008
// EXPECT_WORDS: 0xc1324000 0xc1326008
int main() {
#if defined(__SPARC__)
    asm {
        ld [%o1+4],%f3
        ld [%o1+%o2],%f31
        ldd [%o1+8],%f2
        ldd [%o1+%o2],%f30
        ld [%o1],%fsr
        ld [%o1+%o2],%fsr
        st %f3,[%o1+4]
        st %f31,[%o1+%o2]
        std %f2,[%o1+8]
        std %f30,[%o1+%o2]
        st %fsr,[%o1]
        st %fsr,[%o1+8]
        std %fq,[%o1]
        std %fq,[%o1+8]
    }
#endif
    return 0;
}
