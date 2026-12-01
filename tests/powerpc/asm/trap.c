// tw/twi, trap, and the tw<cond>/tw<cond>i simplified forms.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x7C832008 0x7FFF0008 0x0C83FFFF 0x0FFF7FFF 0x7FE00008 0x7E032008 0x0E03FFFB 0x7E832008
// EXPECT_WORDS: 0x0E83FFFB 0x7C832008 0x0C83FFFB 0x7D832008 0x0D83FFFB 0x7D032008 0x0D03FFFB 0x7D832008
// EXPECT_WORDS: 0x0D83FFFB 0x7F032008 0x0F03FFFB 0x7E832008 0x0E83FFFB 0x7C432008 0x0C43FFFB 0x7CC32008
// EXPECT_WORDS: 0x0CC3FFFB 0x7CA32008 0x0CA3FFFB 0x7C232008 0x0C23FFFB 0x7CA32008 0x0CA3FFFB 0x7CC32008
// EXPECT_WORDS: 0x0CC3FFFB
int main() {
#if defined(__POWERPC__)
    asm {
        tw 4,r3,r4
        tw 31,r31,r0
        twi 4,r3,-1
        twi 31,r31,32767
        trap
        twlt r3,r4
        twlti r3,-5
        twle r3,r4
        twlei r3,-5
        tweq r3,r4
        tweqi r3,-5
        twge r3,r4
        twgei r3,-5
        twgt r3,r4
        twgti r3,-5
        twnl r3,r4
        twnli r3,-5
        twne r3,r4
        twnei r3,-5
        twng r3,r4
        twngi r3,-5
        twllt r3,r4
        twllti r3,-5
        twlle r3,r4
        twllei r3,-5
        twlge r3,r4
        twlgei r3,-5
        twlgt r3,r4
        twlgti r3,-5
        twlnl r3,r4
        twlnli r3,-5
        twlng r3,r4
        twlngi r3,-5
    }
#endif
    return 0;
}
