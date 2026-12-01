// Alpha floating-point loads and stores (ldf/ldg/lds/ldt/stf/stg/sts/stt).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x80220010 0x83FE8000 0x84220010 0x87FE8000 0x88220010 0x8BFE8000
// EXPECT_WORDS: 0x8C220010 0x8FFE8000 0x90220010 0x93FE8000 0x94220010 0x97FE8000
// EXPECT_WORDS: 0x98220010 0x9BFE8000 0x9C220010 0x9FFE8000
int main() {
#if defined(__alpha__)
    asm {
        ldf f1,16(t1)
        ldf f31,-32768(sp)
        ldg f1,16(t1)
        ldg f31,-32768(sp)
        lds f1,16(t1)
        lds f31,-32768(sp)
        ldt f1,16(t1)
        ldt f31,-32768(sp)
        stf f1,16(t1)
        stf f31,-32768(sp)
        stg f1,16(t1)
        stg f31,-32768(sp)
        sts f1,16(t1)
        sts f31,-32768(sp)
        stt f1,16(t1)
        stt f31,-32768(sp)
    }
#endif
    return 0;
}
