// AArch64 sub (immediate, shifted register, extended register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD1000041 0x51000041 0xD1000441 0x51000441 0xD11FFC41 0x511FFC41
// EXPECT_WORDS: 0xD13FFC41 0x513FFC41 0xD1400441 0x51400441 0xD17FFC41 0x517FFC41
// EXPECT_WORDS: 0xD1000041 0x51000041 0xD1400483 0xD17FFC83 0x51401C83 0x910020C5
// EXPECT_WORDS: 0x113FFCC5 0xD10043E0 0x510043E0 0xD10083FF 0xD100013F 0x5100113F
// EXPECT_WORDS: 0xCB1C03BE 0xCB1C03FE 0xCB030041 0x4B030041 0xCB0303E1 0xCB030041
// EXPECT_WORDS: 0xCB030441 0xCB03FC41 0xCB430441 0xCB43FC41 0xCB831C41 0xCB83FC41
// EXPECT_WORDS: 0x4B037C41 0x4B434041 0x4B837C41 0xCB230041 0xCB230841 0x4B231041
// EXPECT_WORDS: 0xCB232041 0xCB232841 0x4B233041 0xCB234041 0xCB234841 0x4B235041
// EXPECT_WORDS: 0xCB238041 0xCB238841 0x4B239041 0xCB23A041 0xCB23A841 0x4B23B041
// EXPECT_WORDS: 0xCB23C041 0xCB23C841 0x4B23D041 0xCB236041 0xCB236C41 0xCB23E041
// EXPECT_WORDS: 0xCB23EC41 0xCB2363E1 0xCB2373E1 0x4B2343E1 0xCB2363FF 0xCB23445F
int main() {
#if defined(__aarch64__)
    asm {
        sub x1, x2, 0
        sub w1, w2, 0
        sub x1, x2, 1
        sub w1, w2, 1
        sub x1, x2, 0x7ff
        sub w1, w2, 0x7ff
        sub x1, x2, 4095
        sub w1, w2, 4095
        sub x1, x2, 1, lsl 12
        sub w1, w2, 1, lsl 12
        sub x1, x2, 4095, lsl 12
        sub w1, w2, 4095, lsl 12
        sub x1, x2, 0, lsl 0
        sub w1, w2, 0, lsl 0
        sub x3, x4, 4096
        sub x3, x4, 0xfff000
        sub w3, w4, 0x7000
        sub x5, x6, -8
        sub w5, w6, -4095
        sub x0, sp, 16
        sub w0, wsp, 16
        sub sp, sp, 32
        sub sp, x9, 0
        sub wsp, w9, 4
        sub x30, x29, x28
        sub x30, xzr, x28
        sub x1, x2, x3
        sub w1, w2, w3
        sub x1, xzr, x3
        sub x1, x2, x3, lsl 0
        sub x1, x2, x3, lsl 1
        sub x1, x2, x3, lsl 63
        sub x1, x2, x3, lsr 1
        sub x1, x2, x3, lsr 63
        sub x1, x2, x3, asr 7
        sub x1, x2, x3, asr 63
        sub w1, w2, w3, lsl 31
        sub w1, w2, w3, lsr 16
        sub w1, w2, w3, asr 31
        sub x1, x2, w3, uxtb
        sub x1, x2, w3, uxtb 2
        sub w1, w2, w3, uxtb 4
        sub x1, x2, w3, uxth
        sub x1, x2, w3, uxth 2
        sub w1, w2, w3, uxth 4
        sub x1, x2, w3, uxtw
        sub x1, x2, w3, uxtw 2
        sub w1, w2, w3, uxtw 4
        sub x1, x2, w3, sxtb
        sub x1, x2, w3, sxtb 2
        sub w1, w2, w3, sxtb 4
        sub x1, x2, w3, sxth
        sub x1, x2, w3, sxth 2
        sub w1, w2, w3, sxth 4
        sub x1, x2, w3, sxtw
        sub x1, x2, w3, sxtw 2
        sub w1, w2, w3, sxtw 4
        sub x1, x2, x3, uxtx
        sub x1, x2, x3, uxtx 3
        sub x1, x2, x3, sxtx
        sub x1, x2, x3, sxtx 3
        sub x1, sp, x3
        sub x1, sp, x3, lsl 4
        sub w1, wsp, w3
        sub sp, sp, x3
        sub sp, x2, w3, uxtw 1
    }
#endif
    return 0;
}
