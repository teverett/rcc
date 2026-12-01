// AArch64 add (immediate, shifted register, extended register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x91000041 0x11000041 0x91000441 0x11000441 0x911FFC41 0x111FFC41
// EXPECT_WORDS: 0x913FFC41 0x113FFC41 0x91400441 0x11400441 0x917FFC41 0x117FFC41
// EXPECT_WORDS: 0x91000041 0x11000041 0x91400483 0x917FFC83 0x11401C83 0xD10020C5
// EXPECT_WORDS: 0x513FFCC5 0x910043E0 0x110043E0 0x910083FF 0x9100013F 0x1100113F
// EXPECT_WORDS: 0x8B1C03BE 0x8B1C03FE 0x8B030041 0x0B030041 0x8B0303E1 0x8B030041
// EXPECT_WORDS: 0x8B030441 0x8B03FC41 0x8B430441 0x8B43FC41 0x8B831C41 0x8B83FC41
// EXPECT_WORDS: 0x0B037C41 0x0B434041 0x0B837C41 0x8B230041 0x8B230841 0x0B231041
// EXPECT_WORDS: 0x8B232041 0x8B232841 0x0B233041 0x8B234041 0x8B234841 0x0B235041
// EXPECT_WORDS: 0x8B238041 0x8B238841 0x0B239041 0x8B23A041 0x8B23A841 0x0B23B041
// EXPECT_WORDS: 0x8B23C041 0x8B23C841 0x0B23D041 0x8B236041 0x8B236C41 0x8B23E041
// EXPECT_WORDS: 0x8B23EC41 0x8B2363E1 0x8B2373E1 0x0B2343E1 0x8B2363FF 0x8B23445F
int main() {
#if defined(__aarch64__)
    asm {
        add x1, x2, 0
        add w1, w2, 0
        add x1, x2, 1
        add w1, w2, 1
        add x1, x2, 0x7ff
        add w1, w2, 0x7ff
        add x1, x2, 4095
        add w1, w2, 4095
        add x1, x2, 1, lsl 12
        add w1, w2, 1, lsl 12
        add x1, x2, 4095, lsl 12
        add w1, w2, 4095, lsl 12
        add x1, x2, 0, lsl 0
        add w1, w2, 0, lsl 0
        add x3, x4, 4096
        add x3, x4, 0xfff000
        add w3, w4, 0x7000
        add x5, x6, -8
        add w5, w6, -4095
        add x0, sp, 16
        add w0, wsp, 16
        add sp, sp, 32
        add sp, x9, 0
        add wsp, w9, 4
        add x30, x29, x28
        add x30, xzr, x28
        add x1, x2, x3
        add w1, w2, w3
        add x1, xzr, x3
        add x1, x2, x3, lsl 0
        add x1, x2, x3, lsl 1
        add x1, x2, x3, lsl 63
        add x1, x2, x3, lsr 1
        add x1, x2, x3, lsr 63
        add x1, x2, x3, asr 7
        add x1, x2, x3, asr 63
        add w1, w2, w3, lsl 31
        add w1, w2, w3, lsr 16
        add w1, w2, w3, asr 31
        add x1, x2, w3, uxtb
        add x1, x2, w3, uxtb 2
        add w1, w2, w3, uxtb 4
        add x1, x2, w3, uxth
        add x1, x2, w3, uxth 2
        add w1, w2, w3, uxth 4
        add x1, x2, w3, uxtw
        add x1, x2, w3, uxtw 2
        add w1, w2, w3, uxtw 4
        add x1, x2, w3, sxtb
        add x1, x2, w3, sxtb 2
        add w1, w2, w3, sxtb 4
        add x1, x2, w3, sxth
        add x1, x2, w3, sxth 2
        add w1, w2, w3, sxth 4
        add x1, x2, w3, sxtw
        add x1, x2, w3, sxtw 2
        add w1, w2, w3, sxtw 4
        add x1, x2, x3, uxtx
        add x1, x2, x3, uxtx 3
        add x1, x2, x3, sxtx
        add x1, x2, x3, sxtx 3
        add x1, sp, x3
        add x1, sp, x3, lsl 4
        add w1, wsp, w3
        add sp, sp, x3
        add sp, x2, w3, uxtw 1
    }
#endif
    return 0;
}
