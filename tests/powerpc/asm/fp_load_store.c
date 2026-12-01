// Floating-point loads and stores, and stfiwx.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0xC0230008 0xC3E08000 0xC8230008 0xCBE08000 0xD0230008 0xD3E08000 0xD8230008 0xDBE08000
// EXPECT_WORDS: 0xC4230008 0xC41FFFF8 0xCC230008 0xCC1FFFF8 0xD4230008 0xD41FFFF8 0xDC230008 0xDC1FFFF8
// EXPECT_WORDS: 0x7C23242E 0x7FFF042E 0x7C2324AE 0x7FFF04AE 0x7C23252E 0x7FFF052E 0x7C2325AE 0x7FFF05AE
// EXPECT_WORDS: 0x7C23246E 0x7FFF046E 0x7C2324EE 0x7FFF04EE 0x7C23256E 0x7FFF056E 0x7C2325EE 0x7FFF05EE
// EXPECT_WORDS: 0x7C2327AE 0x7FE08FAE
int main() {
#if defined(__POWERPC__)
    asm {
        lfs f1,8(r3)
        lfs f31,-32768(r0)
        lfd f1,8(r3)
        lfd f31,-32768(r0)
        stfs f1,8(r3)
        stfs f31,-32768(r0)
        stfd f1,8(r3)
        stfd f31,-32768(r0)
        lfsu f1,8(r3)
        lfsu f0,-8(r31)
        lfdu f1,8(r3)
        lfdu f0,-8(r31)
        stfsu f1,8(r3)
        stfsu f0,-8(r31)
        stfdu f1,8(r3)
        stfdu f0,-8(r31)
        lfsx f1,r3,r4
        lfsx f31,r31,r0
        lfdx f1,r3,r4
        lfdx f31,r31,r0
        stfsx f1,r3,r4
        stfsx f31,r31,r0
        stfdx f1,r3,r4
        stfdx f31,r31,r0
        lfsux f1,r3,r4
        lfsux f31,r31,r0
        lfdux f1,r3,r4
        lfdux f31,r31,r0
        stfsux f1,r3,r4
        stfsux f31,r31,r0
        stfdux f1,r3,r4
        stfdux f31,r31,r0
        stfiwx f1,r3,r4
        stfiwx f31,r0,r17
    }
#endif
    return 0;
}
