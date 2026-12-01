// AArch64 adds (immediate, shifted register, extended register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xB1000041 0x31000041 0xB1000441 0x31000441 0xB11FFC41 0x311FFC41
// EXPECT_WORDS: 0xB13FFC41 0x313FFC41 0xB1400441 0x31400441 0xB17FFC41 0x317FFC41
// EXPECT_WORDS: 0xB1000041 0x31000041 0xB1400483 0xB17FFC83 0x31401C83 0xF10020C5
// EXPECT_WORDS: 0x713FFCC5 0xB10043E0 0x310043E0 0xAB1C03BE 0xAB1C03BF 0xAB030041
// EXPECT_WORDS: 0x2B030041 0xAB0303E1 0xAB030041 0xAB030441 0xAB03FC41 0xAB430441
// EXPECT_WORDS: 0xAB43FC41 0xAB831C41 0xAB83FC41 0x2B037C41 0x2B434041 0x2B837C41
// EXPECT_WORDS: 0xAB230041 0xAB230841 0x2B231041 0xAB232041 0xAB232841 0x2B233041
// EXPECT_WORDS: 0xAB234041 0xAB234841 0x2B235041 0xAB238041 0xAB238841 0x2B239041
// EXPECT_WORDS: 0xAB23A041 0xAB23A841 0x2B23B041 0xAB23C041 0xAB23C841 0x2B23D041
// EXPECT_WORDS: 0xAB236041 0xAB236C41 0xAB23E041 0xAB23EC41 0xAB2363E1 0xAB2373E1
// EXPECT_WORDS: 0x2B2343E1
int main() {
#if defined(__aarch64__)
    asm {
        adds x1, x2, 0
        adds w1, w2, 0
        adds x1, x2, 1
        adds w1, w2, 1
        adds x1, x2, 0x7ff
        adds w1, w2, 0x7ff
        adds x1, x2, 4095
        adds w1, w2, 4095
        adds x1, x2, 1, lsl 12
        adds w1, w2, 1, lsl 12
        adds x1, x2, 4095, lsl 12
        adds w1, w2, 4095, lsl 12
        adds x1, x2, 0, lsl 0
        adds w1, w2, 0, lsl 0
        adds x3, x4, 4096
        adds x3, x4, 0xfff000
        adds w3, w4, 0x7000
        adds x5, x6, -8
        adds w5, w6, -4095
        adds x0, sp, 16
        adds w0, wsp, 16
        adds x30, x29, x28
        adds xzr, x29, x28
        adds x1, x2, x3
        adds w1, w2, w3
        adds x1, xzr, x3
        adds x1, x2, x3, lsl 0
        adds x1, x2, x3, lsl 1
        adds x1, x2, x3, lsl 63
        adds x1, x2, x3, lsr 1
        adds x1, x2, x3, lsr 63
        adds x1, x2, x3, asr 7
        adds x1, x2, x3, asr 63
        adds w1, w2, w3, lsl 31
        adds w1, w2, w3, lsr 16
        adds w1, w2, w3, asr 31
        adds x1, x2, w3, uxtb
        adds x1, x2, w3, uxtb 2
        adds w1, w2, w3, uxtb 4
        adds x1, x2, w3, uxth
        adds x1, x2, w3, uxth 2
        adds w1, w2, w3, uxth 4
        adds x1, x2, w3, uxtw
        adds x1, x2, w3, uxtw 2
        adds w1, w2, w3, uxtw 4
        adds x1, x2, w3, sxtb
        adds x1, x2, w3, sxtb 2
        adds w1, w2, w3, sxtb 4
        adds x1, x2, w3, sxth
        adds x1, x2, w3, sxth 2
        adds w1, w2, w3, sxth 4
        adds x1, x2, w3, sxtw
        adds x1, x2, w3, sxtw 2
        adds w1, w2, w3, sxtw 4
        adds x1, x2, x3, uxtx
        adds x1, x2, x3, uxtx 3
        adds x1, x2, x3, sxtx
        adds x1, x2, x3, sxtx 3
        adds x1, sp, x3
        adds x1, sp, x3, lsl 4
        adds w1, wsp, w3
    }
#endif
    return 0;
}
