// ARM every condition code on data-processing instructions.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0x00821003 0x10821003 0x20821003 0x30821003 0x40821003 0x50821003
// EXPECT_WORDS: 0x60821003 0x70821003 0x80821003 0x90821003 0xA0821003 0xB0821003
// EXPECT_WORDS: 0xC0821003 0xD0821003 0xE0821003 0x20821003 0x30821003 0x02921001
// EXPECT_WORDS: 0x12921001 0x22921001 0x32921001 0x42921001 0x52921001 0x62921001
// EXPECT_WORDS: 0x72921001 0x82921001 0x92921001 0xA2921001 0xB2921001 0xC2921001
// EXPECT_WORDS: 0xD2921001 0xE2921001 0x03A010FF 0x13A010FF 0x23A010FF 0x33A010FF
// EXPECT_WORDS: 0x43A010FF 0x53A010FF 0x63A010FF 0x73A010FF 0x83A010FF 0x93A010FF
// EXPECT_WORDS: 0xA3A010FF 0xB3A010FF 0xC3A010FF 0xD3A010FF 0xE3A010FF 0x01F01312
// EXPECT_WORDS: 0x11F01312 0x21F01312 0x31F01312 0x41F01312 0x51F01312 0x61F01312
// EXPECT_WORDS: 0x71F01312 0x81F01312 0x91F01312 0xA1F01312 0xB1F01312 0xC1F01312
// EXPECT_WORDS: 0xD1F01312 0xE1F01312 0x03510001 0x13510001 0x23510001 0x33510001
// EXPECT_WORDS: 0x43510001 0x53510001 0x63510001 0x73510001 0x83510001 0x93510001
// EXPECT_WORDS: 0xA3510001 0xB3510001 0xC3510001 0xD3510001 0xE3510001 0x011101E2
// EXPECT_WORDS: 0x111101E2 0x211101E2 0x311101E2 0x411101E2 0x511101E2 0x611101E2
// EXPECT_WORDS: 0x711101E2 0x811101E2 0x911101E2 0xA11101E2 0xB11101E2 0xC11101E2
// EXPECT_WORDS: 0xD11101E2 0xE11101E2 0x01A01182 0x11A01182 0x21A01182 0x31A01182
// EXPECT_WORDS: 0x41A01182 0x51A01182 0x61A01182 0x71A01182 0x81A01182 0x91A01182
// EXPECT_WORDS: 0xA1A01182 0xB1A01182 0xC1A01182 0xD1A01182 0xE1A01182 0x01A01062
// EXPECT_WORDS: 0x11A01062 0x21A01062 0x31A01062 0x41A01062 0x51A01062 0x61A01062
// EXPECT_WORDS: 0x71A01062 0x81A01062 0x91A01062 0xA1A01062 0xB1A01062 0xC1A01062
// EXPECT_WORDS: 0xD1A01062 0xE1A01062 0x03011234 0x13011234 0x23011234 0x33011234
// EXPECT_WORDS: 0x43011234 0x53011234 0x63011234 0x73011234 0x83011234 0x93011234
// EXPECT_WORDS: 0xA3011234 0xB3011234 0xC3011234 0xD3011234 0xE3011234 0x03411234
// EXPECT_WORDS: 0x13411234 0x23411234 0x33411234 0x43411234 0x53411234 0x63411234
// EXPECT_WORDS: 0x73411234 0x83411234 0x93411234 0xA3411234 0xB3411234 0xC3411234
// EXPECT_WORDS: 0xD3411234 0xE3411234 0x024F1004 0x124F1004 0x224F1004 0x324F1004
// EXPECT_WORDS: 0x424F1004 0x524F1004 0x624F1004 0x724F1004 0x824F1004 0x924F1004
// EXPECT_WORDS: 0xA24F1004 0xB24F1004 0xC24F1004 0xD24F1004 0xE24F1004
int main() {
#if defined(__ARMV7A__)
    asm {
        addeq r1, r2, r3
        addne r1, r2, r3
        addcs r1, r2, r3
        addcc r1, r2, r3
        addmi r1, r2, r3
        addpl r1, r2, r3
        addvs r1, r2, r3
        addvc r1, r2, r3
        addhi r1, r2, r3
        addls r1, r2, r3
        addge r1, r2, r3
        addlt r1, r2, r3
        addgt r1, r2, r3
        addle r1, r2, r3
        addal r1, r2, r3
        addhs r1, r2, r3
        addlo r1, r2, r3
        addseq r1, r2, 1
        addsne r1, r2, 1
        addscs r1, r2, 1
        addscc r1, r2, 1
        addsmi r1, r2, 1
        addspl r1, r2, 1
        addsvs r1, r2, 1
        addsvc r1, r2, 1
        addshi r1, r2, 1
        addsls r1, r2, 1
        addsge r1, r2, 1
        addslt r1, r2, 1
        addsgt r1, r2, 1
        addsle r1, r2, 1
        addsal r1, r2, 1
        moveq r1, 255
        movne r1, 255
        movcs r1, 255
        movcc r1, 255
        movmi r1, 255
        movpl r1, 255
        movvs r1, 255
        movvc r1, 255
        movhi r1, 255
        movls r1, 255
        movge r1, 255
        movlt r1, 255
        movgt r1, 255
        movle r1, 255
        moval r1, 255
        mvnseq r1, r2, lsl r3
        mvnsne r1, r2, lsl r3
        mvnscs r1, r2, lsl r3
        mvnscc r1, r2, lsl r3
        mvnsmi r1, r2, lsl r3
        mvnspl r1, r2, lsl r3
        mvnsvs r1, r2, lsl r3
        mvnsvc r1, r2, lsl r3
        mvnshi r1, r2, lsl r3
        mvnsls r1, r2, lsl r3
        mvnsge r1, r2, lsl r3
        mvnslt r1, r2, lsl r3
        mvnsgt r1, r2, lsl r3
        mvnsle r1, r2, lsl r3
        mvnsal r1, r2, lsl r3
        cmpeq r1, 1
        cmpne r1, 1
        cmpcs r1, 1
        cmpcc r1, 1
        cmpmi r1, 1
        cmppl r1, 1
        cmpvs r1, 1
        cmpvc r1, 1
        cmphi r1, 1
        cmpls r1, 1
        cmpge r1, 1
        cmplt r1, 1
        cmpgt r1, 1
        cmple r1, 1
        cmpal r1, 1
        tsteq r1, r2, ror 3
        tstne r1, r2, ror 3
        tstcs r1, r2, ror 3
        tstcc r1, r2, ror 3
        tstmi r1, r2, ror 3
        tstpl r1, r2, ror 3
        tstvs r1, r2, ror 3
        tstvc r1, r2, ror 3
        tsthi r1, r2, ror 3
        tstls r1, r2, ror 3
        tstge r1, r2, ror 3
        tstlt r1, r2, ror 3
        tstgt r1, r2, ror 3
        tstle r1, r2, ror 3
        tstal r1, r2, ror 3
        lsleq r1, r2, 3
        lslne r1, r2, 3
        lslcs r1, r2, 3
        lslcc r1, r2, 3
        lslmi r1, r2, 3
        lslpl r1, r2, 3
        lslvs r1, r2, 3
        lslvc r1, r2, 3
        lslhi r1, r2, 3
        lslls r1, r2, 3
        lslge r1, r2, 3
        lsllt r1, r2, 3
        lslgt r1, r2, 3
        lslle r1, r2, 3
        lslal r1, r2, 3
        rrxeq r1, r2
        rrxne r1, r2
        rrxcs r1, r2
        rrxcc r1, r2
        rrxmi r1, r2
        rrxpl r1, r2
        rrxvs r1, r2
        rrxvc r1, r2
        rrxhi r1, r2
        rrxls r1, r2
        rrxge r1, r2
        rrxlt r1, r2
        rrxgt r1, r2
        rrxle r1, r2
        rrxal r1, r2
        movweq r1, 0x1234
        movwne r1, 0x1234
        movwcs r1, 0x1234
        movwcc r1, 0x1234
        movwmi r1, 0x1234
        movwpl r1, 0x1234
        movwvs r1, 0x1234
        movwvc r1, 0x1234
        movwhi r1, 0x1234
        movwls r1, 0x1234
        movwge r1, 0x1234
        movwlt r1, 0x1234
        movwgt r1, 0x1234
        movwle r1, 0x1234
        movwal r1, 0x1234
        movteq r1, 0x1234
        movtne r1, 0x1234
        movtcs r1, 0x1234
        movtcc r1, 0x1234
        movtmi r1, 0x1234
        movtpl r1, 0x1234
        movtvs r1, 0x1234
        movtvc r1, 0x1234
        movthi r1, 0x1234
        movtls r1, 0x1234
        movtge r1, 0x1234
        movtlt r1, 0x1234
        movtgt r1, 0x1234
        movtle r1, 0x1234
        movtal r1, 0x1234
        adreq r1, L152
        L152:
        adrne r1, L153
        L153:
        adrcs r1, L154
        L154:
        adrcc r1, L155
        L155:
        adrmi r1, L156
        L156:
        adrpl r1, L157
        L157:
        adrvs r1, L158
        L158:
        adrvc r1, L159
        L159:
        adrhi r1, L160
        L160:
        adrls r1, L161
        L161:
        adrge r1, L162
        L162:
        adrlt r1, L163
        L163:
        adrgt r1, L164
        L164:
        adrle r1, L165
        L165:
        adral r1, L166
        L166:
    }
#endif
    return 0;
}
