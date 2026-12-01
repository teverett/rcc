// Stores, including the unaligned word halves (sb/sh/sw/swl/swr).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0xA1280008 0xA3A8FFF8 0xA1280000 0xA21F7FFF 0xA21F8000 0xA5280008
// EXPECT_WORDS: 0xA7A8FFF8 0xA5280000 0xA61F7FFF 0xA61F8000 0xAD280008 0xAFA8FFF8
// EXPECT_WORDS: 0xAD280000 0xAE1F7FFF 0xAE1F8000 0xA9280008 0xABA8FFF8 0xA9280000
// EXPECT_WORDS: 0xAA1F7FFF 0xAA1F8000 0xB9280008 0xBBA8FFF8 0xB9280000 0xBA1F7FFF
// EXPECT_WORDS: 0xBA1F8000
int main() {
#if defined(__R10000__)
    asm {
        sb t0,8(t1)
        sb t0,-8(sp)
        sb t0,(t1)
        sb ra,32767(s0)
        sb ra,-32768(s0)
        sh t0,8(t1)
        sh t0,-8(sp)
        sh t0,(t1)
        sh ra,32767(s0)
        sh ra,-32768(s0)
        sw t0,8(t1)
        sw t0,-8(sp)
        sw t0,(t1)
        sw ra,32767(s0)
        sw ra,-32768(s0)
        swl t0,8(t1)
        swl t0,-8(sp)
        swl t0,(t1)
        swl ra,32767(s0)
        swl ra,-32768(s0)
        swr t0,8(t1)
        swr t0,-8(sp)
        swr t0,(t1)
        swr ra,32767(s0)
        swr ra,-32768(s0)
    }
#endif
    return 0;
}
