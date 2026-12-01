// RDY/RDASR/RDPSR/RDWIM/RDTBR and WRY/WRASR/WRPSR/WRWIM/WRTBR.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x91400000 0xa1480000 0xa3500000 0xa5580000 0x93444000 0x8f47c000
// EXPECT_WORDS: 0x8182400a 0x81803fff 0x818a400a 0x818c2020 0x81924000 0x81902002
// EXPECT_WORDS: 0x819a4000 0x81986fff 0xa382400a 0xbf826005
int main() {
#if defined(__SPARC__)
    asm {
        rd %y,%o0
        rd %psr,%l0
        rd %wim,%l1
        rd %tbr,%l2
        rd %asr17,%o1
        rd %asr31,%g7
        wr %o1,%o2,%y
        wr %g0,-1,%y
        wr %o1,%o2,%psr
        wr %l0,0x20,%psr
        wr %o1,%g0,%wim
        wr %g0,2,%wim
        wr %o1,%g0,%tbr
        wr %g1,4095,%tbr
        wr %o1,%o2,%asr17
        wr %o1,5,%asr31
    }
#endif
    return 0;
}
