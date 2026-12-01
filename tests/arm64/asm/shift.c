// AArch64 shifts (immediate and register) and extr.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD340FC41 0xD37FF841 0xD3618041 0xD3607C41 0xD3410041 0x53007C41
// EXPECT_WORDS: 0x531F7841 0x53103C41 0x53010041 0x9AC32041 0x1AC32041 0x9AC620A4
// EXPECT_WORDS: 0x1AC620A4 0xD340FC41 0xD341FC41 0xD35FFC41 0xD360FC41 0xD37FFC41
// EXPECT_WORDS: 0x53007C41 0x53017C41 0x53107C41 0x531F7C41 0x9AC32441 0x1AC32441
// EXPECT_WORDS: 0x9AC624A4 0x1AC624A4 0x9340FC41 0x9341FC41 0x935FFC41 0x9360FC41
// EXPECT_WORDS: 0x937FFC41 0x13007C41 0x13017C41 0x13107C41 0x131F7C41 0x9AC32841
// EXPECT_WORDS: 0x1AC32841 0x9AC628A4 0x1AC628A4 0x93C20041 0x93C20441 0x93C27C41
// EXPECT_WORDS: 0x93C28041 0x93C2FC41 0x13820041 0x13820441 0x13824041 0x13827C41
// EXPECT_WORDS: 0x9AC32C41 0x1AC32C41 0x9AC62CA4 0x1AC62CA4 0x93C30041 0x93C3FC41
// EXPECT_WORDS: 0x93C34441 0x13830041 0x13837C41
int main() {
#if defined(__aarch64__)
    asm {
        lsl x1, x2, 0
        lsl x1, x2, 1
        lsl x1, x2, 31
        lsl x1, x2, 32
        lsl x1, x2, 63
        lsl w1, w2, 0
        lsl w1, w2, 1
        lsl w1, w2, 16
        lsl w1, w2, 31
        lsl x1, x2, x3
        lsl w1, w2, w3
        lslv x4, x5, x6
        lslv w4, w5, w6
        lsr x1, x2, 0
        lsr x1, x2, 1
        lsr x1, x2, 31
        lsr x1, x2, 32
        lsr x1, x2, 63
        lsr w1, w2, 0
        lsr w1, w2, 1
        lsr w1, w2, 16
        lsr w1, w2, 31
        lsr x1, x2, x3
        lsr w1, w2, w3
        lsrv x4, x5, x6
        lsrv w4, w5, w6
        asr x1, x2, 0
        asr x1, x2, 1
        asr x1, x2, 31
        asr x1, x2, 32
        asr x1, x2, 63
        asr w1, w2, 0
        asr w1, w2, 1
        asr w1, w2, 16
        asr w1, w2, 31
        asr x1, x2, x3
        asr w1, w2, w3
        asrv x4, x5, x6
        asrv w4, w5, w6
        ror x1, x2, 0
        ror x1, x2, 1
        ror x1, x2, 31
        ror x1, x2, 32
        ror x1, x2, 63
        ror w1, w2, 0
        ror w1, w2, 1
        ror w1, w2, 16
        ror w1, w2, 31
        ror x1, x2, x3
        ror w1, w2, w3
        rorv x4, x5, x6
        rorv w4, w5, w6
        extr x1, x2, x3, 0
        extr x1, x2, x3, 63
        extr x1, x2, x3, 17
        extr w1, w2, w3, 0
        extr w1, w2, w3, 31
    }
#endif
    return 0;
}
