// ARM every condition code on multiply instructions.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0x00010392 0x10010392 0x20010392 0x30010392 0x40010392 0x50010392
// EXPECT_WORDS: 0x60010392 0x70010392 0x80010392 0x90010392 0xA0010392 0xB0010392
// EXPECT_WORDS: 0xC0010392 0xD0010392 0xE0010392 0x00214392 0x10214392 0x20214392
// EXPECT_WORDS: 0x30214392 0x40214392 0x50214392 0x60214392 0x70214392 0x80214392
// EXPECT_WORDS: 0x90214392 0xA0214392 0xB0214392 0xC0214392 0xD0214392 0xE0214392
// EXPECT_WORDS: 0x00821493 0x10821493 0x20821493 0x30821493 0x40821493 0x50821493
// EXPECT_WORDS: 0x60821493 0x70821493 0x80821493 0x90821493 0xA0821493 0xB0821493
// EXPECT_WORDS: 0xC0821493 0xD0821493 0xE0821493 0x00F21493 0x10F21493 0x20F21493
// EXPECT_WORDS: 0x30F21493 0x40F21493 0x50F21493 0x60F21493 0x70F21493 0x80F21493
// EXPECT_WORDS: 0x90F21493 0xA0F21493 0xB0F21493 0xC0F21493 0xD0F21493 0xE0F21493
// EXPECT_WORDS: 0x01014382 0x11014382 0x21014382 0x31014382 0x41014382 0x51014382
// EXPECT_WORDS: 0x61014382 0x71014382 0x81014382 0x91014382 0xA1014382 0xB1014382
// EXPECT_WORDS: 0xC1014382 0xD1014382 0xE1014382 0x012103E2 0x112103E2 0x212103E2
// EXPECT_WORDS: 0x312103E2 0x412103E2 0x512103E2 0x612103E2 0x712103E2 0x812103E2
// EXPECT_WORDS: 0x912103E2 0xA12103E2 0xB12103E2 0xC12103E2 0xD12103E2 0xE12103E2
// EXPECT_WORDS: 0x01031052 0x11031052 0x21031052 0x31031052 0x41031052 0x51031052
// EXPECT_WORDS: 0x61031052 0x71031052 0x81031052 0x91031052 0xA1031052 0xB1031052
// EXPECT_WORDS: 0xC1031052 0xD1031052 0xE1031052 0x0711F312 0x1711F312 0x2711F312
// EXPECT_WORDS: 0x3711F312 0x4711F312 0x5711F312 0x6711F312 0x7711F312 0x8711F312
// EXPECT_WORDS: 0x9711F312 0xA711F312 0xB711F312 0xC711F312 0xD711F312 0xE711F312
// EXPECT_WORDS: 0x0751F312 0x1751F312 0x2751F312 0x3751F312 0x4751F312 0x5751F312
// EXPECT_WORDS: 0x6751F312 0x7751F312 0x8751F312 0x9751F312 0xA751F312 0xB751F312
// EXPECT_WORDS: 0xC751F312 0xD751F312 0xE751F312 0x07814312 0x17814312 0x27814312
// EXPECT_WORDS: 0x37814312 0x47814312 0x57814312 0x67814312 0x77814312 0x87814312
// EXPECT_WORDS: 0x97814312 0xA7814312 0xB7814312 0xC7814312 0xD7814312 0xE7814312
int main() {
#if defined(__ARMV7A__)
    asm {
        muleq r1, r2, r3
        mulne r1, r2, r3
        mulcs r1, r2, r3
        mulcc r1, r2, r3
        mulmi r1, r2, r3
        mulpl r1, r2, r3
        mulvs r1, r2, r3
        mulvc r1, r2, r3
        mulhi r1, r2, r3
        mulls r1, r2, r3
        mulge r1, r2, r3
        mullt r1, r2, r3
        mulgt r1, r2, r3
        mulle r1, r2, r3
        mulal r1, r2, r3
        mlaeq r1, r2, r3, r4
        mlane r1, r2, r3, r4
        mlacs r1, r2, r3, r4
        mlacc r1, r2, r3, r4
        mlami r1, r2, r3, r4
        mlapl r1, r2, r3, r4
        mlavs r1, r2, r3, r4
        mlavc r1, r2, r3, r4
        mlahi r1, r2, r3, r4
        mlals r1, r2, r3, r4
        mlage r1, r2, r3, r4
        mlalt r1, r2, r3, r4
        mlagt r1, r2, r3, r4
        mlale r1, r2, r3, r4
        mlaal r1, r2, r3, r4
        umulleq r1, r2, r3, r4
        umullne r1, r2, r3, r4
        umullcs r1, r2, r3, r4
        umullcc r1, r2, r3, r4
        umullmi r1, r2, r3, r4
        umullpl r1, r2, r3, r4
        umullvs r1, r2, r3, r4
        umullvc r1, r2, r3, r4
        umullhi r1, r2, r3, r4
        umullls r1, r2, r3, r4
        umullge r1, r2, r3, r4
        umulllt r1, r2, r3, r4
        umullgt r1, r2, r3, r4
        umullle r1, r2, r3, r4
        umullal r1, r2, r3, r4
        smlalseq r1, r2, r3, r4
        smlalsne r1, r2, r3, r4
        smlalscs r1, r2, r3, r4
        smlalscc r1, r2, r3, r4
        smlalsmi r1, r2, r3, r4
        smlalspl r1, r2, r3, r4
        smlalsvs r1, r2, r3, r4
        smlalsvc r1, r2, r3, r4
        smlalshi r1, r2, r3, r4
        smlalsls r1, r2, r3, r4
        smlalsge r1, r2, r3, r4
        smlalslt r1, r2, r3, r4
        smlalsgt r1, r2, r3, r4
        smlalsle r1, r2, r3, r4
        smlalsal r1, r2, r3, r4
        smlabbeq r1, r2, r3, r4
        smlabbne r1, r2, r3, r4
        smlabbcs r1, r2, r3, r4
        smlabbcc r1, r2, r3, r4
        smlabbmi r1, r2, r3, r4
        smlabbpl r1, r2, r3, r4
        smlabbvs r1, r2, r3, r4
        smlabbvc r1, r2, r3, r4
        smlabbhi r1, r2, r3, r4
        smlabbls r1, r2, r3, r4
        smlabbge r1, r2, r3, r4
        smlabblt r1, r2, r3, r4
        smlabbgt r1, r2, r3, r4
        smlabble r1, r2, r3, r4
        smlabbal r1, r2, r3, r4
        smulwteq r1, r2, r3
        smulwtne r1, r2, r3
        smulwtcs r1, r2, r3
        smulwtcc r1, r2, r3
        smulwtmi r1, r2, r3
        smulwtpl r1, r2, r3
        smulwtvs r1, r2, r3
        smulwtvc r1, r2, r3
        smulwthi r1, r2, r3
        smulwtls r1, r2, r3
        smulwtge r1, r2, r3
        smulwtlt r1, r2, r3
        smulwtgt r1, r2, r3
        smulwtle r1, r2, r3
        smulwtal r1, r2, r3
        qaddeq r1, r2, r3
        qaddne r1, r2, r3
        qaddcs r1, r2, r3
        qaddcc r1, r2, r3
        qaddmi r1, r2, r3
        qaddpl r1, r2, r3
        qaddvs r1, r2, r3
        qaddvc r1, r2, r3
        qaddhi r1, r2, r3
        qaddls r1, r2, r3
        qaddge r1, r2, r3
        qaddlt r1, r2, r3
        qaddgt r1, r2, r3
        qaddle r1, r2, r3
        qaddal r1, r2, r3
        sdiveq r1, r2, r3
        sdivne r1, r2, r3
        sdivcs r1, r2, r3
        sdivcc r1, r2, r3
        sdivmi r1, r2, r3
        sdivpl r1, r2, r3
        sdivvs r1, r2, r3
        sdivvc r1, r2, r3
        sdivhi r1, r2, r3
        sdivls r1, r2, r3
        sdivge r1, r2, r3
        sdivlt r1, r2, r3
        sdivgt r1, r2, r3
        sdivle r1, r2, r3
        sdival r1, r2, r3
        smmuleq r1, r2, r3
        smmulne r1, r2, r3
        smmulcs r1, r2, r3
        smmulcc r1, r2, r3
        smmulmi r1, r2, r3
        smmulpl r1, r2, r3
        smmulvs r1, r2, r3
        smmulvc r1, r2, r3
        smmulhi r1, r2, r3
        smmulls r1, r2, r3
        smmulge r1, r2, r3
        smmullt r1, r2, r3
        smmulgt r1, r2, r3
        smmulle r1, r2, r3
        smmulal r1, r2, r3
        usada8eq r1, r2, r3, r4
        usada8ne r1, r2, r3, r4
        usada8cs r1, r2, r3, r4
        usada8cc r1, r2, r3, r4
        usada8mi r1, r2, r3, r4
        usada8pl r1, r2, r3, r4
        usada8vs r1, r2, r3, r4
        usada8vc r1, r2, r3, r4
        usada8hi r1, r2, r3, r4
        usada8ls r1, r2, r3, r4
        usada8ge r1, r2, r3, r4
        usada8lt r1, r2, r3, r4
        usada8gt r1, r2, r3, r4
        usada8le r1, r2, r3, r4
        usada8al r1, r2, r3, r4
    }
#endif
    return 0;
}
