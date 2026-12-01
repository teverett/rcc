// 8008 accumulator group, MCS-8 register and memory forms (10 PPP SSS).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x80 0x81 0x82 0x83 0x84 0x85 0x86 0x87 0x88 0x89 0x8A 0x8B 0x8C 0x8D 0x8E 0x8F 0x90 0x91 0x92 0x93 0x94 0x95 0x96 0x97
// EXPECT_BYTES: 0x98 0x99 0x9A 0x9B 0x9C 0x9D 0x9E 0x9F 0xA0 0xA1 0xA2 0xA3 0xA4 0xA5 0xA6 0xA7 0xA8 0xA9 0xAA 0xAB 0xAC 0xAD 0xAE 0xAF
// EXPECT_BYTES: 0xB0 0xB1 0xB2 0xB3 0xB4 0xB5 0xB6 0xB7 0xB8 0xB9 0xBA 0xBB 0xBC 0xBD 0xBE 0xBF
int main() {
#if defined(__8008__)
    asm {
        ada
        adb
        adc
        add
        ade
        adh
        adl
        adm
        aca
        acb
        acc
        acd
        ace
        ach
        acl
        acm
        sua
        sub
        suc
        sud
        sue
        suh
        sul
        sum
        sba
        sbb
        sbc
        sbd
        sbe
        sbh
        sbl
        sbm
        nda
        ndb
        ndc
        ndd
        nde
        ndh
        ndl
        ndm
        xra
        xrb
        xrc
        xrd
        xre
        xrh
        xrl
        xrm
        ora
        orb
        orc
        ord
        ore
        orh
        orl
        orm
        cpa
        cpb
        cpc
        cpd
        cpe
        cph
        cpl
        cpm
    }
#endif
    return 0;
}
