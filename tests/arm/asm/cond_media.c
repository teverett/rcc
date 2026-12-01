// ARM every condition code on media instructions.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0x06121F13 0x16121F13 0x26121F13 0x36121F13 0x46121F13 0x56121F13
// EXPECT_WORDS: 0x66121F13 0x76121F13 0x86121F13 0x96121F13 0xA6121F13 0xB6121F13
// EXPECT_WORDS: 0xC6121F13 0xD6121F13 0xE6121F13 0x06821FB3 0x16821FB3 0x26821FB3
// EXPECT_WORDS: 0x36821FB3 0x46821FB3 0x56821FB3 0x66821FB3 0x76821FB3 0x86821FB3
// EXPECT_WORDS: 0x96821FB3 0xA6821FB3 0xB6821FB3 0xC6821FB3 0xD6821FB3 0xE6821FB3
// EXPECT_WORDS: 0x06AF1072 0x16AF1072 0x26AF1072 0x36AF1072 0x46AF1072 0x56AF1072
// EXPECT_WORDS: 0x66AF1072 0x76AF1072 0x86AF1072 0x96AF1072 0xA6AF1072 0xB6AF1072
// EXPECT_WORDS: 0xC6AF1072 0xD6AF1072 0xE6AF1072 0x06F21473 0x16F21473 0x26F21473
// EXPECT_WORDS: 0x36F21473 0x46F21473 0x56F21473 0x66F21473 0x76F21473 0x86F21473
// EXPECT_WORDS: 0x96F21473 0xA6F21473 0xB6F21473 0xC6F21473 0xD6F21473 0xE6F21473
// EXPECT_WORDS: 0x06A71012 0x16A71012 0x26A71012 0x36A71012 0x46A71012 0x56A71012
// EXPECT_WORDS: 0x66A71012 0x76A71012 0x86A71012 0x96A71012 0xA6A71012 0xB6A71012
// EXPECT_WORDS: 0xC6A71012 0xD6A71012 0xE6A71012 0x06E41F32 0x16E41F32 0x26E41F32
// EXPECT_WORDS: 0x36E41F32 0x46E41F32 0x56E41F32 0x66E41F32 0x76E41F32 0x86E41F32
// EXPECT_WORDS: 0x96E41F32 0xA6E41F32 0xB6E41F32 0xC6E41F32 0xD6E41F32 0xE6E41F32
// EXPECT_WORDS: 0x06821013 0x16821013 0x26821013 0x36821013 0x46821013 0x56821013
// EXPECT_WORDS: 0x66821013 0x76821013 0x86821013 0x96821013 0xA6821013 0xB6821013
// EXPECT_WORDS: 0xC6821013 0xD6821013 0xE6821013 0x06BF1F32 0x16BF1F32 0x26BF1F32
// EXPECT_WORDS: 0x36BF1F32 0x46BF1F32 0x56BF1F32 0x66BF1F32 0x76BF1F32 0x86BF1F32
// EXPECT_WORDS: 0x96BF1F32 0xA6BF1F32 0xB6BF1F32 0xC6BF1F32 0xD6BF1F32 0xE6BF1F32
// EXPECT_WORDS: 0x016F1F12 0x116F1F12 0x216F1F12 0x316F1F12 0x416F1F12 0x516F1F12
// EXPECT_WORDS: 0x616F1F12 0x716F1F12 0x816F1F12 0x916F1F12 0xA16F1F12 0xB16F1F12
// EXPECT_WORDS: 0xC16F1F12 0xD16F1F12 0xE16F1F12 0x07E311D2 0x17E311D2 0x27E311D2
// EXPECT_WORDS: 0x37E311D2 0x47E311D2 0x57E311D2 0x67E311D2 0x77E311D2 0x87E311D2
// EXPECT_WORDS: 0x97E311D2 0xA7E311D2 0xB7E311D2 0xC7E311D2 0xD7E311D2 0xE7E311D2
// EXPECT_WORDS: 0x07C61192 0x17C61192 0x27C61192 0x37C61192 0x47C61192 0x57C61192
// EXPECT_WORDS: 0x67C61192 0x77C61192 0x87C61192 0x97C61192 0xA7C61192 0xB7C61192
// EXPECT_WORDS: 0xC7C61192 0xD7C61192 0xE7C61192
int main() {
#if defined(__ARMV7A__)
    asm {
        sadd16eq r1, r2, r3
        sadd16ne r1, r2, r3
        sadd16cs r1, r2, r3
        sadd16cc r1, r2, r3
        sadd16mi r1, r2, r3
        sadd16pl r1, r2, r3
        sadd16vs r1, r2, r3
        sadd16vc r1, r2, r3
        sadd16hi r1, r2, r3
        sadd16ls r1, r2, r3
        sadd16ge r1, r2, r3
        sadd16lt r1, r2, r3
        sadd16gt r1, r2, r3
        sadd16le r1, r2, r3
        sadd16al r1, r2, r3
        seleq r1, r2, r3
        selne r1, r2, r3
        selcs r1, r2, r3
        selcc r1, r2, r3
        selmi r1, r2, r3
        selpl r1, r2, r3
        selvs r1, r2, r3
        selvc r1, r2, r3
        selhi r1, r2, r3
        sells r1, r2, r3
        selge r1, r2, r3
        sellt r1, r2, r3
        selgt r1, r2, r3
        selle r1, r2, r3
        selal r1, r2, r3
        sxtbeq r1, r2
        sxtbne r1, r2
        sxtbcs r1, r2
        sxtbcc r1, r2
        sxtbmi r1, r2
        sxtbpl r1, r2
        sxtbvs r1, r2
        sxtbvc r1, r2
        sxtbhi r1, r2
        sxtbls r1, r2
        sxtbge r1, r2
        sxtblt r1, r2
        sxtbgt r1, r2
        sxtble r1, r2
        sxtbal r1, r2
        uxtaheq r1, r2, r3, ror 8
        uxtahne r1, r2, r3, ror 8
        uxtahcs r1, r2, r3, ror 8
        uxtahcc r1, r2, r3, ror 8
        uxtahmi r1, r2, r3, ror 8
        uxtahpl r1, r2, r3, ror 8
        uxtahvs r1, r2, r3, ror 8
        uxtahvc r1, r2, r3, ror 8
        uxtahhi r1, r2, r3, ror 8
        uxtahls r1, r2, r3, ror 8
        uxtahge r1, r2, r3, ror 8
        uxtahlt r1, r2, r3, ror 8
        uxtahgt r1, r2, r3, ror 8
        uxtahle r1, r2, r3, ror 8
        uxtahal r1, r2, r3, ror 8
        ssateq r1, 8, r2
        ssatne r1, 8, r2
        ssatcs r1, 8, r2
        ssatcc r1, 8, r2
        ssatmi r1, 8, r2
        ssatpl r1, 8, r2
        ssatvs r1, 8, r2
        ssatvc r1, 8, r2
        ssathi r1, 8, r2
        ssatls r1, 8, r2
        ssatge r1, 8, r2
        ssatlt r1, 8, r2
        ssatgt r1, 8, r2
        ssatle r1, 8, r2
        ssatal r1, 8, r2
        usat16eq r1, 4, r2
        usat16ne r1, 4, r2
        usat16cs r1, 4, r2
        usat16cc r1, 4, r2
        usat16mi r1, 4, r2
        usat16pl r1, 4, r2
        usat16vs r1, 4, r2
        usat16vc r1, 4, r2
        usat16hi r1, 4, r2
        usat16ls r1, 4, r2
        usat16ge r1, 4, r2
        usat16lt r1, 4, r2
        usat16gt r1, 4, r2
        usat16le r1, 4, r2
        usat16al r1, 4, r2
        pkhbteq r1, r2, r3
        pkhbtne r1, r2, r3
        pkhbtcs r1, r2, r3
        pkhbtcc r1, r2, r3
        pkhbtmi r1, r2, r3
        pkhbtpl r1, r2, r3
        pkhbtvs r1, r2, r3
        pkhbtvc r1, r2, r3
        pkhbthi r1, r2, r3
        pkhbtls r1, r2, r3
        pkhbtge r1, r2, r3
        pkhbtlt r1, r2, r3
        pkhbtgt r1, r2, r3
        pkhbtle r1, r2, r3
        pkhbtal r1, r2, r3
        reveq r1, r2
        revne r1, r2
        revcs r1, r2
        revcc r1, r2
        revmi r1, r2
        revpl r1, r2
        revvs r1, r2
        revvc r1, r2
        revhi r1, r2
        revls r1, r2
        revge r1, r2
        revlt r1, r2
        revgt r1, r2
        revle r1, r2
        reval r1, r2
        clzeq r1, r2
        clzne r1, r2
        clzcs r1, r2
        clzcc r1, r2
        clzmi r1, r2
        clzpl r1, r2
        clzvs r1, r2
        clzvc r1, r2
        clzhi r1, r2
        clzls r1, r2
        clzge r1, r2
        clzlt r1, r2
        clzgt r1, r2
        clzle r1, r2
        clzal r1, r2
        ubfxeq r1, r2, 3, 4
        ubfxne r1, r2, 3, 4
        ubfxcs r1, r2, 3, 4
        ubfxcc r1, r2, 3, 4
        ubfxmi r1, r2, 3, 4
        ubfxpl r1, r2, 3, 4
        ubfxvs r1, r2, 3, 4
        ubfxvc r1, r2, 3, 4
        ubfxhi r1, r2, 3, 4
        ubfxls r1, r2, 3, 4
        ubfxge r1, r2, 3, 4
        ubfxlt r1, r2, 3, 4
        ubfxgt r1, r2, 3, 4
        ubfxle r1, r2, 3, 4
        ubfxal r1, r2, 3, 4
        bfieq r1, r2, 3, 4
        bfine r1, r2, 3, 4
        bfics r1, r2, 3, 4
        bficc r1, r2, 3, 4
        bfimi r1, r2, 3, 4
        bfipl r1, r2, 3, 4
        bfivs r1, r2, 3, 4
        bfivc r1, r2, 3, 4
        bfihi r1, r2, 3, 4
        bfils r1, r2, 3, 4
        bfige r1, r2, 3, 4
        bfilt r1, r2, 3, 4
        bfigt r1, r2, 3, 4
        bfile r1, r2, 3, 4
        bfial r1, r2, 3, 4
    }
#endif
    return 0;
}
