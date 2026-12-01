// Cortex-M3 (ARMv7-M) 'coprocessor' group: cdp, cdp2, mcr, mcr2, mcrr, mcrr2, mrc, mrc2, mrrc, mrrc2.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xEE24 0x31C5 0xEEFF 0xFFEF 0xEE00 0x0000 0xFE24 0x31C5 0xFE72 0x1E83
// EXPECT_HALFWORDS: 0xEE01 0x0072 0xEEEF 0xCFFE 0xEE22 0x1113 0xEE11 0x0072 0xEEFF 0xCFFE
// EXPECT_HALFWORDS: 0xEE32 0x1113 0xFE01 0x0072 0xFEEF 0xCFFE 0xFE22 0x1113 0xFE11 0x0072
// EXPECT_HALFWORDS: 0xFEFF 0xCFFE 0xFE32 0x1113 0xEE11 0xFE15 0xEC44 0x3125 0xEC4E 0xCFFF
// EXPECT_HALFWORDS: 0xEC54 0x3125 0xEC5E 0xCFFF 0xFC44 0x3125 0xFC4E 0xCFFF 0xFC54 0x3125
// EXPECT_HALFWORDS: 0xFC5E 0xCFFF
int main() {
#if defined(__STM32__)
    asm {
        cdp p1, 2, c3, c4, c5, 6
        cdp p15, 15, c15, c15, c15, 7
        cdp p0, 0, c0, c0, c0, 0
        cdp2 p1, 2, c3, c4, c5, 6
        cdp2 p14, 7, c1, c2, c3, 4
        mcr p0, 0, r0, c1, c2, 3
        mcr p15, 7, r12, c15, c14, 7
        mcr p1, 1, r1, c2, c3
        mrc p0, 0, r0, c1, c2, 3
        mrc p15, 7, r12, c15, c14, 7
        mrc p1, 1, r1, c2, c3
        mcr2 p0, 0, r0, c1, c2, 3
        mcr2 p15, 7, r12, c15, c14, 7
        mcr2 p1, 1, r1, c2, c3
        mrc2 p0, 0, r0, c1, c2, 3
        mrc2 p15, 7, r12, c15, c14, 7
        mrc2 p1, 1, r1, c2, c3
        mrc p14, 0, apsr_nzcv, c1, c5, 0
        mcrr p1, 2, r3, r4, c5
        mcrr p15, 15, r12, lr, c15
        mrrc p1, 2, r3, r4, c5
        mrrc p15, 15, r12, lr, c15
        mcrr2 p1, 2, r3, r4, c5
        mcrr2 p15, 15, r12, lr, c15
        mrrc2 p1, 2, r3, r4, c5
        mrrc2 p15, 15, r12, lr, c15
    }
#endif
    return 0;
}
