// Loads, including the unaligned word halves (lb/lbu/lh/lhu/lw/lwl/lwr).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x81280008 0x83A8FFF8 0x81280000 0x821F7FFF 0x821F8000 0x91280008
// EXPECT_WORDS: 0x93A8FFF8 0x91280000 0x921F7FFF 0x921F8000 0x85280008 0x87A8FFF8
// EXPECT_WORDS: 0x85280000 0x861F7FFF 0x861F8000 0x95280008 0x97A8FFF8 0x95280000
// EXPECT_WORDS: 0x961F7FFF 0x961F8000 0x8D280008 0x8FA8FFF8 0x8D280000 0x8E1F7FFF
// EXPECT_WORDS: 0x8E1F8000 0x89280008 0x8BA8FFF8 0x89280000 0x8A1F7FFF 0x8A1F8000
// EXPECT_WORDS: 0x99280008 0x9BA8FFF8 0x99280000 0x9A1F7FFF 0x9A1F8000
int main() {
#if defined(__R10000__)
    asm {
        lb t0,8(t1)
        lb t0,-8(sp)
        lb t0,(t1)
        lb ra,32767(s0)
        lb ra,-32768(s0)
        lbu t0,8(t1)
        lbu t0,-8(sp)
        lbu t0,(t1)
        lbu ra,32767(s0)
        lbu ra,-32768(s0)
        lh t0,8(t1)
        lh t0,-8(sp)
        lh t0,(t1)
        lh ra,32767(s0)
        lh ra,-32768(s0)
        lhu t0,8(t1)
        lhu t0,-8(sp)
        lhu t0,(t1)
        lhu ra,32767(s0)
        lhu ra,-32768(s0)
        lw t0,8(t1)
        lw t0,-8(sp)
        lw t0,(t1)
        lw ra,32767(s0)
        lw ra,-32768(s0)
        lwl t0,8(t1)
        lwl t0,-8(sp)
        lwl t0,(t1)
        lwl ra,32767(s0)
        lwl ra,-32768(s0)
        lwr t0,8(t1)
        lwr t0,-8(sp)
        lwr t0,(t1)
        lwr ra,32767(s0)
        lwr ra,-32768(s0)
    }
#endif
    return 0;
}
