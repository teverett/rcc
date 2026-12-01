// ARM every condition code on load/store, block transfer and synchronization instructions.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0x05921004 0x15921004 0x25921004 0x35921004 0x45921004 0x55921004
// EXPECT_WORDS: 0x65921004 0x75921004 0x85921004 0x95921004 0xA5921004 0xB5921004
// EXPECT_WORDS: 0xC5921004 0xD5921004 0xE5921004 0x06421003 0x16421003 0x26421003
// EXPECT_WORDS: 0x36421003 0x46421003 0x56421003 0x66421003 0x76421003 0x86421003
// EXPECT_WORDS: 0x96421003 0xA6421003 0xB6421003 0xC6421003 0xD6421003 0xE6421003
// EXPECT_WORDS: 0x04B21004 0x14B21004 0x24B21004 0x34B21004 0x44B21004 0x54B21004
// EXPECT_WORDS: 0x64B21004 0x74B21004 0x84B21004 0x94B21004 0xA4B21004 0xB4B21004
// EXPECT_WORDS: 0xC4B21004 0xD4B21004 0xE4B21004 0x01D210B4 0x11D210B4 0x21D210B4
// EXPECT_WORDS: 0x31D210B4 0x41D210B4 0x51D210B4 0x61D210B4 0x71D210B4 0x81D210B4
// EXPECT_WORDS: 0x91D210B4 0xA1D210B4 0xB1D210B4 0xC1D210B4 0xD1D210B4 0xE1D210B4
// EXPECT_WORDS: 0x01B210D3 0x11B210D3 0x21B210D3 0x31B210D3 0x41B210D3 0x51B210D3
// EXPECT_WORDS: 0x61B210D3 0x71B210D3 0x81B210D3 0x91B210D3 0xA1B210D3 0xB1B210D3
// EXPECT_WORDS: 0xC1B210D3 0xD1B210D3 0xE1B210D3 0x01C240F0 0x11C240F0 0x21C240F0
// EXPECT_WORDS: 0x31C240F0 0x41C240F0 0x51C240F0 0x61C240F0 0x71C240F0 0x81C240F0
// EXPECT_WORDS: 0x91C240F0 0xA1C240F0 0xB1C240F0 0xC1C240F0 0xD1C240F0 0xE1C240F0
// EXPECT_WORDS: 0x00F210B2 0x10F210B2 0x20F210B2 0x30F210B2 0x40F210B2 0x50F210B2
// EXPECT_WORDS: 0x60F210B2 0x70F210B2 0x80F210B2 0x90F210B2 0xA0F210B2 0xB0F210B2
// EXPECT_WORDS: 0xC0F210B2 0xD0F210B2 0xE0F210B2 0x08B2000A 0x18B2000A 0x28B2000A
// EXPECT_WORDS: 0x38B2000A 0x48B2000A 0x58B2000A 0x68B2000A 0x78B2000A 0x88B2000A
// EXPECT_WORDS: 0x98B2000A 0xA8B2000A 0xB8B2000A 0xC8B2000A 0xD8B2000A 0xE8B2000A
// EXPECT_WORDS: 0x092D4010 0x192D4010 0x292D4010 0x392D4010 0x492D4010 0x592D4010
// EXPECT_WORDS: 0x692D4010 0x792D4010 0x892D4010 0x992D4010 0xA92D4010 0xB92D4010
// EXPECT_WORDS: 0xC92D4010 0xD92D4010 0xE92D4010 0x092D4010 0x192D4010 0x292D4010
// EXPECT_WORDS: 0x392D4010 0x492D4010 0x592D4010 0x692D4010 0x792D4010 0x892D4010
// EXPECT_WORDS: 0x992D4010 0xA92D4010 0xB92D4010 0xC92D4010 0xD92D4010 0xE92D4010
// EXPECT_WORDS: 0x049D0004 0x149D0004 0x249D0004 0x349D0004 0x449D0004 0x549D0004
// EXPECT_WORDS: 0x649D0004 0x749D0004 0x849D0004 0x949D0004 0xA49D0004 0xB49D0004
// EXPECT_WORDS: 0xC49D0004 0xD49D0004 0xE49D0004 0x01031092 0x11031092 0x21031092
// EXPECT_WORDS: 0x31031092 0x41031092 0x51031092 0x61031092 0x71031092 0x81031092
// EXPECT_WORDS: 0x91031092 0xA1031092 0xB1031092 0xC1031092 0xD1031092 0xE1031092
// EXPECT_WORDS: 0x01921F9F 0x11921F9F 0x21921F9F 0x31921F9F 0x41921F9F 0x51921F9F
// EXPECT_WORDS: 0x61921F9F 0x71921F9F 0x81921F9F 0x91921F9F 0xA1921F9F 0xB1921F9F
// EXPECT_WORDS: 0xC1921F9F 0xD1921F9F 0xE1921F9F 0x01A41F92 0x11A41F92 0x21A41F92
// EXPECT_WORDS: 0x31A41F92 0x41A41F92 0x51A41F92 0x61A41F92 0x71A41F92 0x81A41F92
// EXPECT_WORDS: 0x91A41F92 0xA1A41F92 0xB1A41F92 0xC1A41F92 0xD1A41F92 0xE1A41F92
int main() {
#if defined(__ARMV7A__)
    asm {
        ldreq r1, [r2+4]
        ldrne r1, [r2+4]
        ldrcs r1, [r2+4]
        ldrcc r1, [r2+4]
        ldrmi r1, [r2+4]
        ldrpl r1, [r2+4]
        ldrvs r1, [r2+4]
        ldrvc r1, [r2+4]
        ldrhi r1, [r2+4]
        ldrls r1, [r2+4]
        ldrge r1, [r2+4]
        ldrlt r1, [r2+4]
        ldrgt r1, [r2+4]
        ldrle r1, [r2+4]
        ldral r1, [r2+4]
        strbeq r1, [r2], -r3
        strbne r1, [r2], -r3
        strbcs r1, [r2], -r3
        strbcc r1, [r2], -r3
        strbmi r1, [r2], -r3
        strbpl r1, [r2], -r3
        strbvs r1, [r2], -r3
        strbvc r1, [r2], -r3
        strbhi r1, [r2], -r3
        strbls r1, [r2], -r3
        strbge r1, [r2], -r3
        strblt r1, [r2], -r3
        strbgt r1, [r2], -r3
        strble r1, [r2], -r3
        strbal r1, [r2], -r3
        ldrteq r1, [r2], 4
        ldrtne r1, [r2], 4
        ldrtcs r1, [r2], 4
        ldrtcc r1, [r2], 4
        ldrtmi r1, [r2], 4
        ldrtpl r1, [r2], 4
        ldrtvs r1, [r2], 4
        ldrtvc r1, [r2], 4
        ldrthi r1, [r2], 4
        ldrtls r1, [r2], 4
        ldrtge r1, [r2], 4
        ldrtlt r1, [r2], 4
        ldrtgt r1, [r2], 4
        ldrtle r1, [r2], 4
        ldrtal r1, [r2], 4
        ldrheq r1, [r2+4]
        ldrhne r1, [r2+4]
        ldrhcs r1, [r2+4]
        ldrhcc r1, [r2+4]
        ldrhmi r1, [r2+4]
        ldrhpl r1, [r2+4]
        ldrhvs r1, [r2+4]
        ldrhvc r1, [r2+4]
        ldrhhi r1, [r2+4]
        ldrhls r1, [r2+4]
        ldrhge r1, [r2+4]
        ldrhlt r1, [r2+4]
        ldrhgt r1, [r2+4]
        ldrhle r1, [r2+4]
        ldrhal r1, [r2+4]
        ldrsbeq r1, wb [r2+r3]
        ldrsbne r1, wb [r2+r3]
        ldrsbcs r1, wb [r2+r3]
        ldrsbcc r1, wb [r2+r3]
        ldrsbmi r1, wb [r2+r3]
        ldrsbpl r1, wb [r2+r3]
        ldrsbvs r1, wb [r2+r3]
        ldrsbvc r1, wb [r2+r3]
        ldrsbhi r1, wb [r2+r3]
        ldrsbls r1, wb [r2+r3]
        ldrsbge r1, wb [r2+r3]
        ldrsblt r1, wb [r2+r3]
        ldrsbgt r1, wb [r2+r3]
        ldrsble r1, wb [r2+r3]
        ldrsbal r1, wb [r2+r3]
        strdeq r4, r5, [r2]
        strdne r4, r5, [r2]
        strdcs r4, r5, [r2]
        strdcc r4, r5, [r2]
        strdmi r4, r5, [r2]
        strdpl r4, r5, [r2]
        strdvs r4, r5, [r2]
        strdvc r4, r5, [r2]
        strdhi r4, r5, [r2]
        strdls r4, r5, [r2]
        strdge r4, r5, [r2]
        strdlt r4, r5, [r2]
        strdgt r4, r5, [r2]
        strdle r4, r5, [r2]
        strdal r4, r5, [r2]
        ldrhteq r1, [r2], 2
        ldrhtne r1, [r2], 2
        ldrhtcs r1, [r2], 2
        ldrhtcc r1, [r2], 2
        ldrhtmi r1, [r2], 2
        ldrhtpl r1, [r2], 2
        ldrhtvs r1, [r2], 2
        ldrhtvc r1, [r2], 2
        ldrhthi r1, [r2], 2
        ldrhtls r1, [r2], 2
        ldrhtge r1, [r2], 2
        ldrhtlt r1, [r2], 2
        ldrhtgt r1, [r2], 2
        ldrhtle r1, [r2], 2
        ldrhtal r1, [r2], 2
        ldmiaeq wb r2, r1, r3
        ldmiane wb r2, r1, r3
        ldmiacs wb r2, r1, r3
        ldmiacc wb r2, r1, r3
        ldmiami wb r2, r1, r3
        ldmiapl wb r2, r1, r3
        ldmiavs wb r2, r1, r3
        ldmiavc wb r2, r1, r3
        ldmiahi wb r2, r1, r3
        ldmials wb r2, r1, r3
        ldmiage wb r2, r1, r3
        ldmialt wb r2, r1, r3
        ldmiagt wb r2, r1, r3
        ldmiale wb r2, r1, r3
        ldmiaal wb r2, r1, r3
        stmdbeq wb sp, r4, lr
        stmdbne wb sp, r4, lr
        stmdbcs wb sp, r4, lr
        stmdbcc wb sp, r4, lr
        stmdbmi wb sp, r4, lr
        stmdbpl wb sp, r4, lr
        stmdbvs wb sp, r4, lr
        stmdbvc wb sp, r4, lr
        stmdbhi wb sp, r4, lr
        stmdbls wb sp, r4, lr
        stmdbge wb sp, r4, lr
        stmdblt wb sp, r4, lr
        stmdbgt wb sp, r4, lr
        stmdble wb sp, r4, lr
        stmdbal wb sp, r4, lr
        pusheq r4, lr
        pushne r4, lr
        pushcs r4, lr
        pushcc r4, lr
        pushmi r4, lr
        pushpl r4, lr
        pushvs r4, lr
        pushvc r4, lr
        pushhi r4, lr
        pushls r4, lr
        pushge r4, lr
        pushlt r4, lr
        pushgt r4, lr
        pushle r4, lr
        pushal r4, lr
        popeq r0
        popne r0
        popcs r0
        popcc r0
        popmi r0
        poppl r0
        popvs r0
        popvc r0
        pophi r0
        popls r0
        popge r0
        poplt r0
        popgt r0
        pople r0
        popal r0
        swpeq r1, r2, [r3]
        swpne r1, r2, [r3]
        swpcs r1, r2, [r3]
        swpcc r1, r2, [r3]
        swpmi r1, r2, [r3]
        swppl r1, r2, [r3]
        swpvs r1, r2, [r3]
        swpvc r1, r2, [r3]
        swphi r1, r2, [r3]
        swpls r1, r2, [r3]
        swpge r1, r2, [r3]
        swplt r1, r2, [r3]
        swpgt r1, r2, [r3]
        swple r1, r2, [r3]
        swpal r1, r2, [r3]
        ldrexeq r1, [r2]
        ldrexne r1, [r2]
        ldrexcs r1, [r2]
        ldrexcc r1, [r2]
        ldrexmi r1, [r2]
        ldrexpl r1, [r2]
        ldrexvs r1, [r2]
        ldrexvc r1, [r2]
        ldrexhi r1, [r2]
        ldrexls r1, [r2]
        ldrexge r1, [r2]
        ldrexlt r1, [r2]
        ldrexgt r1, [r2]
        ldrexle r1, [r2]
        ldrexal r1, [r2]
        strexdeq r1, r2, r3, [r4]
        strexdne r1, r2, r3, [r4]
        strexdcs r1, r2, r3, [r4]
        strexdcc r1, r2, r3, [r4]
        strexdmi r1, r2, r3, [r4]
        strexdpl r1, r2, r3, [r4]
        strexdvs r1, r2, r3, [r4]
        strexdvc r1, r2, r3, [r4]
        strexdhi r1, r2, r3, [r4]
        strexdls r1, r2, r3, [r4]
        strexdge r1, r2, r3, [r4]
        strexdlt r1, r2, r3, [r4]
        strexdgt r1, r2, r3, [r4]
        strexdle r1, r2, r3, [r4]
        strexdal r1, r2, r3, [r4]
    }
#endif
    return 0;
}
