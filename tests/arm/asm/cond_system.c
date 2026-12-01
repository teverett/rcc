// ARM every condition code on status-register, hint and exception instructions.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0x010F1000 0x110F1000 0x210F1000 0x310F1000 0x410F1000 0x510F1000
// EXPECT_WORDS: 0x610F1000 0x710F1000 0x810F1000 0x910F1000 0xA10F1000 0xB10F1000
// EXPECT_WORDS: 0xC10F1000 0xD10F1000 0xE10F1000 0x0129F002 0x1129F002 0x2129F002
// EXPECT_WORDS: 0x3129F002 0x4129F002 0x5129F002 0x6129F002 0x7129F002 0x8129F002
// EXPECT_WORDS: 0x9129F002 0xA129F002 0xB129F002 0xC129F002 0xD129F002 0xE129F002
// EXPECT_WORDS: 0x0328F102 0x1328F102 0x2328F102 0x3328F102 0x4328F102 0x5328F102
// EXPECT_WORDS: 0x6328F102 0x7328F102 0x8328F102 0x9328F102 0xA328F102 0xB328F102
// EXPECT_WORDS: 0xC328F102 0xD328F102 0xE328F102 0x010F1300 0x110F1300 0x210F1300
// EXPECT_WORDS: 0x310F1300 0x410F1300 0x510F1300 0x610F1300 0x710F1300 0x810F1300
// EXPECT_WORDS: 0x910F1300 0xA10F1300 0xB10F1300 0xC10F1300 0xD10F1300 0xE10F1300
// EXPECT_WORDS: 0x0F000123 0x1F000123 0x2F000123 0x3F000123 0x4F000123 0x5F000123
// EXPECT_WORDS: 0x6F000123 0x7F000123 0x8F000123 0x9F000123 0xAF000123 0xBF000123
// EXPECT_WORDS: 0xCF000123 0xDF000123 0xEF000123 0x0320F000 0x1320F000 0x2320F000
// EXPECT_WORDS: 0x3320F000 0x4320F000 0x5320F000 0x6320F000 0x7320F000 0x8320F000
// EXPECT_WORDS: 0x9320F000 0xA320F000 0xB320F000 0xC320F000 0xD320F000 0xE320F000
// EXPECT_WORDS: 0x0320F003 0x1320F003 0x2320F003 0x3320F003 0x4320F003 0x5320F003
// EXPECT_WORDS: 0x6320F003 0x7320F003 0x8320F003 0x9320F003 0xA320F003 0xB320F003
// EXPECT_WORDS: 0xC320F003 0xD320F003 0xE320F003 0x0320F0F3 0x1320F0F3 0x2320F0F3
// EXPECT_WORDS: 0x3320F0F3 0x4320F0F3 0x5320F0F3 0x6320F0F3 0x7320F0F3 0x8320F0F3
// EXPECT_WORDS: 0x9320F0F3 0xA320F0F3 0xB320F0F3 0xC320F0F3 0xD320F0F3 0xE320F0F3
// EXPECT_WORDS: 0x01600071 0x11600071 0x21600071 0x31600071 0x41600071 0x51600071
// EXPECT_WORDS: 0x61600071 0x71600071 0x81600071 0x91600071 0xA1600071 0xB1600071
// EXPECT_WORDS: 0xC1600071 0xD1600071 0xE1600071 0x0160006E 0x1160006E 0x2160006E
// EXPECT_WORDS: 0x3160006E 0x4160006E 0x5160006E 0x6160006E 0x7160006E 0x8160006E
// EXPECT_WORDS: 0x9160006E 0xA160006E 0xB160006E 0xC160006E 0xD160006E 0xE160006E
int main() {
#if defined(__ARMV7A__)
    asm {
        mrseq r1, apsr
        mrsne r1, apsr
        mrscs r1, apsr
        mrscc r1, apsr
        mrsmi r1, apsr
        mrspl r1, apsr
        mrsvs r1, apsr
        mrsvc r1, apsr
        mrshi r1, apsr
        mrsls r1, apsr
        mrsge r1, apsr
        mrslt r1, apsr
        mrsgt r1, apsr
        mrsle r1, apsr
        mrsal r1, apsr
        msreq cpsr_fc, r2
        msrne cpsr_fc, r2
        msrcs cpsr_fc, r2
        msrcc cpsr_fc, r2
        msrmi cpsr_fc, r2
        msrpl cpsr_fc, r2
        msrvs cpsr_fc, r2
        msrvc cpsr_fc, r2
        msrhi cpsr_fc, r2
        msrls cpsr_fc, r2
        msrge cpsr_fc, r2
        msrlt cpsr_fc, r2
        msrgt cpsr_fc, r2
        msrle cpsr_fc, r2
        msral cpsr_fc, r2
        msreq apsr_nzcvq, 0x80000000
        msrne apsr_nzcvq, 0x80000000
        msrcs apsr_nzcvq, 0x80000000
        msrcc apsr_nzcvq, 0x80000000
        msrmi apsr_nzcvq, 0x80000000
        msrpl apsr_nzcvq, 0x80000000
        msrvs apsr_nzcvq, 0x80000000
        msrvc apsr_nzcvq, 0x80000000
        msrhi apsr_nzcvq, 0x80000000
        msrls apsr_nzcvq, 0x80000000
        msrge apsr_nzcvq, 0x80000000
        msrlt apsr_nzcvq, 0x80000000
        msrgt apsr_nzcvq, 0x80000000
        msrle apsr_nzcvq, 0x80000000
        msral apsr_nzcvq, 0x80000000
        mrseq r1, sp_hyp
        mrsne r1, sp_hyp
        mrscs r1, sp_hyp
        mrscc r1, sp_hyp
        mrsmi r1, sp_hyp
        mrspl r1, sp_hyp
        mrsvs r1, sp_hyp
        mrsvc r1, sp_hyp
        mrshi r1, sp_hyp
        mrsls r1, sp_hyp
        mrsge r1, sp_hyp
        mrslt r1, sp_hyp
        mrsgt r1, sp_hyp
        mrsle r1, sp_hyp
        mrsal r1, sp_hyp
        svceq 0x123
        svcne 0x123
        svccs 0x123
        svccc 0x123
        svcmi 0x123
        svcpl 0x123
        svcvs 0x123
        svcvc 0x123
        svchi 0x123
        svcls 0x123
        svcge 0x123
        svclt 0x123
        svcgt 0x123
        svcle 0x123
        svcal 0x123
        nopeq
        nopne
        nopcs
        nopcc
        nopmi
        noppl
        nopvs
        nopvc
        nophi
        nopls
        nopge
        noplt
        nopgt
        nople
        nopal
        wfieq
        wfine
        wfics
        wficc
        wfimi
        wfipl
        wfivs
        wfivc
        wfihi
        wfils
        wfige
        wfilt
        wfigt
        wfile
        wfial
        dbgeq 3
        dbgne 3
        dbgcs 3
        dbgcc 3
        dbgmi 3
        dbgpl 3
        dbgvs 3
        dbgvc 3
        dbghi 3
        dbgls 3
        dbgge 3
        dbglt 3
        dbggt 3
        dbgle 3
        dbgal 3
        smceq 1
        smcne 1
        smccs 1
        smccc 1
        smcmi 1
        smcpl 1
        smcvs 1
        smcvc 1
        smchi 1
        smcls 1
        smcge 1
        smclt 1
        smcgt 1
        smcle 1
        smcal 1
        ereteq
        eretne
        eretcs
        eretcc
        eretmi
        eretpl
        eretvs
        eretvc
        erethi
        eretls
        eretge
        eretlt
        eretgt
        eretle
        eretal
    }
#endif
    return 0;
}
