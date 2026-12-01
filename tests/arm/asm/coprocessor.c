// ARM generic coprocessor register transfers and data operations.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xEE2431C5 0xFE2431C5 0xEEF0FF01 0xFEF0FF01 0xEE0000E0 0xFE0000E0
// EXPECT_WORDS: 0xEE021F93 0xFE021F93 0xEEEFEE10 0xFEEFEE10 0xEE2000F1 0xFE2000F1
// EXPECT_WORDS: 0xEE121F93 0xFE121F93 0xEEFFEE10 0xFEFFEE10 0xEE3000F1 0xFE3000F1
// EXPECT_WORDS: 0xEE11FF10 0xEC443125 0xFC443125 0xEC4E0FFF 0xFC4E0FFF 0xEC543125
// EXPECT_WORDS: 0xFC543125 0xEC5E0FFF 0xFC5E0FFF
int main() {
#if defined(__ARMV7A__)
    asm {
        cdp p1, 2, c3, c4, c5, 6
        cdp2 p1, 2, c3, c4, c5, 6
        cdp p15, 15, c15, c0, c1, 0
        cdp2 p15, 15, c15, c0, c1, 0
        cdp p0, 0, c0, c0, c0, 7
        cdp2 p0, 0, c0, c0, c0, 7
        mcr p15, 0, r1, c2, c3, 4
        mcr2 p15, 0, r1, c2, c3, 4
        mcr p14, 7, lr, c15, c0
        mcr2 p14, 7, lr, c15, c0
        mcr p0, 1, r0, c0, c1, 7
        mcr2 p0, 1, r0, c0, c1, 7
        mrc p15, 0, r1, c2, c3, 4
        mrc2 p15, 0, r1, c2, c3, 4
        mrc p14, 7, lr, c15, c0
        mrc2 p14, 7, lr, c15, c0
        mrc p0, 1, r0, c0, c1, 7
        mrc2 p0, 1, r0, c0, c1, 7
        mrc p15, 0, apsr_nzcv, c1, c0, 0
        mcrr p1, 2, r3, r4, c5
        mcrr2 p1, 2, r3, r4, c5
        mcrr p15, 15, r0, lr, c15
        mcrr2 p15, 15, r0, lr, c15
        mrrc p1, 2, r3, r4, c5
        mrrc2 p1, 2, r3, r4, c5
        mrrc p15, 15, r0, lr, c15
        mrrc2 p15, 15, r0, lr, c15
    }
#endif
    return 0;
}
