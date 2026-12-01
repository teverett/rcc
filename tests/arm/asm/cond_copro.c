// ARM every condition code on coprocessor instructions.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0x0E2431C5 0x1E2431C5 0x2E2431C5 0x3E2431C5 0x4E2431C5 0x5E2431C5
// EXPECT_WORDS: 0x6E2431C5 0x7E2431C5 0x8E2431C5 0x9E2431C5 0xAE2431C5 0xBE2431C5
// EXPECT_WORDS: 0xCE2431C5 0xDE2431C5 0xEE2431C5 0x0E021F93 0x1E021F93 0x2E021F93
// EXPECT_WORDS: 0x3E021F93 0x4E021F93 0x5E021F93 0x6E021F93 0x7E021F93 0x8E021F93
// EXPECT_WORDS: 0x9E021F93 0xAE021F93 0xBE021F93 0xCE021F93 0xDE021F93 0xEE021F93
// EXPECT_WORDS: 0x0E121F93 0x1E121F93 0x2E121F93 0x3E121F93 0x4E121F93 0x5E121F93
// EXPECT_WORDS: 0x6E121F93 0x7E121F93 0x8E121F93 0x9E121F93 0xAE121F93 0xBE121F93
// EXPECT_WORDS: 0xCE121F93 0xDE121F93 0xEE121F93 0x0C443125 0x1C443125 0x2C443125
// EXPECT_WORDS: 0x3C443125 0x4C443125 0x5C443125 0x6C443125 0x7C443125 0x8C443125
// EXPECT_WORDS: 0x9C443125 0xAC443125 0xBC443125 0xCC443125 0xDC443125 0xEC443125
// EXPECT_WORDS: 0x0C543125 0x1C543125 0x2C543125 0x3C543125 0x4C543125 0x5C543125
// EXPECT_WORDS: 0x6C543125 0x7C543125 0x8C543125 0x9C543125 0xAC543125 0xBC543125
// EXPECT_WORDS: 0xCC543125 0xDC543125 0xEC543125 0x0D932101 0x1D932101 0x2D932101
// EXPECT_WORDS: 0x3D932101 0x4D932101 0x5D932101 0x6D932101 0x7D932101 0x8D932101
// EXPECT_WORDS: 0x9D932101 0xAD932101 0xBD932101 0xCD932101 0xDD932101 0xED932101
// EXPECT_WORDS: 0x0C632102 0x1C632102 0x2C632102 0x3C632102 0x4C632102 0x5C632102
// EXPECT_WORDS: 0x6C632102 0x7C632102 0x8C632102 0x9C632102 0xAC632102 0xBC632102
// EXPECT_WORDS: 0xCC632102 0xDC632102 0xEC632102
int main() {
#if defined(__ARMV7A__)
    asm {
        cdpeq p1, 2, c3, c4, c5, 6
        cdpne p1, 2, c3, c4, c5, 6
        cdpcs p1, 2, c3, c4, c5, 6
        cdpcc p1, 2, c3, c4, c5, 6
        cdpmi p1, 2, c3, c4, c5, 6
        cdppl p1, 2, c3, c4, c5, 6
        cdpvs p1, 2, c3, c4, c5, 6
        cdpvc p1, 2, c3, c4, c5, 6
        cdphi p1, 2, c3, c4, c5, 6
        cdpls p1, 2, c3, c4, c5, 6
        cdpge p1, 2, c3, c4, c5, 6
        cdplt p1, 2, c3, c4, c5, 6
        cdpgt p1, 2, c3, c4, c5, 6
        cdple p1, 2, c3, c4, c5, 6
        cdpal p1, 2, c3, c4, c5, 6
        mcreq p15, 0, r1, c2, c3, 4
        mcrne p15, 0, r1, c2, c3, 4
        mcrcs p15, 0, r1, c2, c3, 4
        mcrcc p15, 0, r1, c2, c3, 4
        mcrmi p15, 0, r1, c2, c3, 4
        mcrpl p15, 0, r1, c2, c3, 4
        mcrvs p15, 0, r1, c2, c3, 4
        mcrvc p15, 0, r1, c2, c3, 4
        mcrhi p15, 0, r1, c2, c3, 4
        mcrls p15, 0, r1, c2, c3, 4
        mcrge p15, 0, r1, c2, c3, 4
        mcrlt p15, 0, r1, c2, c3, 4
        mcrgt p15, 0, r1, c2, c3, 4
        mcrle p15, 0, r1, c2, c3, 4
        mcral p15, 0, r1, c2, c3, 4
        mrceq p15, 0, r1, c2, c3, 4
        mrcne p15, 0, r1, c2, c3, 4
        mrccs p15, 0, r1, c2, c3, 4
        mrccc p15, 0, r1, c2, c3, 4
        mrcmi p15, 0, r1, c2, c3, 4
        mrcpl p15, 0, r1, c2, c3, 4
        mrcvs p15, 0, r1, c2, c3, 4
        mrcvc p15, 0, r1, c2, c3, 4
        mrchi p15, 0, r1, c2, c3, 4
        mrcls p15, 0, r1, c2, c3, 4
        mrcge p15, 0, r1, c2, c3, 4
        mrclt p15, 0, r1, c2, c3, 4
        mrcgt p15, 0, r1, c2, c3, 4
        mrcle p15, 0, r1, c2, c3, 4
        mrcal p15, 0, r1, c2, c3, 4
        mcrreq p1, 2, r3, r4, c5
        mcrrne p1, 2, r3, r4, c5
        mcrrcs p1, 2, r3, r4, c5
        mcrrcc p1, 2, r3, r4, c5
        mcrrmi p1, 2, r3, r4, c5
        mcrrpl p1, 2, r3, r4, c5
        mcrrvs p1, 2, r3, r4, c5
        mcrrvc p1, 2, r3, r4, c5
        mcrrhi p1, 2, r3, r4, c5
        mcrrls p1, 2, r3, r4, c5
        mcrrge p1, 2, r3, r4, c5
        mcrrlt p1, 2, r3, r4, c5
        mcrrgt p1, 2, r3, r4, c5
        mcrrle p1, 2, r3, r4, c5
        mcrral p1, 2, r3, r4, c5
        mrrceq p1, 2, r3, r4, c5
        mrrcne p1, 2, r3, r4, c5
        mrrccs p1, 2, r3, r4, c5
        mrrccc p1, 2, r3, r4, c5
        mrrcmi p1, 2, r3, r4, c5
        mrrcpl p1, 2, r3, r4, c5
        mrrcvs p1, 2, r3, r4, c5
        mrrcvc p1, 2, r3, r4, c5
        mrrchi p1, 2, r3, r4, c5
        mrrcls p1, 2, r3, r4, c5
        mrrcge p1, 2, r3, r4, c5
        mrrclt p1, 2, r3, r4, c5
        mrrcgt p1, 2, r3, r4, c5
        mrrcle p1, 2, r3, r4, c5
        mrrcal p1, 2, r3, r4, c5
        ldceq p1, c2, [r3+4]
        ldcne p1, c2, [r3+4]
        ldccs p1, c2, [r3+4]
        ldccc p1, c2, [r3+4]
        ldcmi p1, c2, [r3+4]
        ldcpl p1, c2, [r3+4]
        ldcvs p1, c2, [r3+4]
        ldcvc p1, c2, [r3+4]
        ldchi p1, c2, [r3+4]
        ldcls p1, c2, [r3+4]
        ldcge p1, c2, [r3+4]
        ldclt p1, c2, [r3+4]
        ldcgt p1, c2, [r3+4]
        ldcle p1, c2, [r3+4]
        ldcal p1, c2, [r3+4]
        stcleq p1, c2, [r3], -8
        stclne p1, c2, [r3], -8
        stclcs p1, c2, [r3], -8
        stclcc p1, c2, [r3], -8
        stclmi p1, c2, [r3], -8
        stclpl p1, c2, [r3], -8
        stclvs p1, c2, [r3], -8
        stclvc p1, c2, [r3], -8
        stclhi p1, c2, [r3], -8
        stclls p1, c2, [r3], -8
        stclge p1, c2, [r3], -8
        stcllt p1, c2, [r3], -8
        stclgt p1, c2, [r3], -8
        stclle p1, c2, [r3], -8
        stclal p1, c2, [r3], -8
    }
#endif
    return 0;
}
