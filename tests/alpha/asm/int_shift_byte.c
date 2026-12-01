// Alpha opcode 0x12 shifts and byte manipulation.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x48220043 0x483FF043 0x482200C3 0x483FF0C3 0x48220163 0x483FF163
// EXPECT_WORDS: 0x48220243 0x483FF243 0x482202C3 0x483FF2C3 0x48220363 0x483FF363
// EXPECT_WORDS: 0x48220443 0x483FF443 0x482204C3 0x483FF4C3 0x48220563 0x483FF563
// EXPECT_WORDS: 0x48220603 0x483FF603 0x48220623 0x483FF623 0x48220643 0x483FF643
// EXPECT_WORDS: 0x48220683 0x483FF683 0x482206C3 0x483FF6C3 0x48220723 0x483FF723
// EXPECT_WORDS: 0x48220763 0x483FF763 0x48220783 0x483FF783 0x48220A43 0x483FFA43
// EXPECT_WORDS: 0x48220AE3 0x483FFAE3 0x48220B43 0x483FFB43 0x48220C43 0x483FFC43
// EXPECT_WORDS: 0x48220CE3 0x483FFCE3 0x48220D43 0x483FFD43 0x48220E43 0x483FFE43
// EXPECT_WORDS: 0x48220EE3 0x483FFEE3 0x48220F43 0x483FFF43
int main() {
#if defined(__alpha__)
    asm {
        mskbl t0,t1,t2
        mskbl t0,255,t2
        extbl t0,t1,t2
        extbl t0,255,t2
        insbl t0,t1,t2
        insbl t0,255,t2
        mskwl t0,t1,t2
        mskwl t0,255,t2
        extwl t0,t1,t2
        extwl t0,255,t2
        inswl t0,t1,t2
        inswl t0,255,t2
        mskll t0,t1,t2
        mskll t0,255,t2
        extll t0,t1,t2
        extll t0,255,t2
        insll t0,t1,t2
        insll t0,255,t2
        zap t0,t1,t2
        zap t0,255,t2
        zapnot t0,t1,t2
        zapnot t0,255,t2
        mskql t0,t1,t2
        mskql t0,255,t2
        srl t0,t1,t2
        srl t0,255,t2
        extql t0,t1,t2
        extql t0,255,t2
        sll t0,t1,t2
        sll t0,255,t2
        insql t0,t1,t2
        insql t0,255,t2
        sra t0,t1,t2
        sra t0,255,t2
        mskwh t0,t1,t2
        mskwh t0,255,t2
        inswh t0,t1,t2
        inswh t0,255,t2
        extwh t0,t1,t2
        extwh t0,255,t2
        msklh t0,t1,t2
        msklh t0,255,t2
        inslh t0,t1,t2
        inslh t0,255,t2
        extlh t0,t1,t2
        extlh t0,255,t2
        mskqh t0,t1,t2
        mskqh t0,255,t2
        insqh t0,t1,t2
        insqh t0,255,t2
        extqh t0,t1,t2
        extqh t0,255,t2
    }
#endif
    return 0;
}
