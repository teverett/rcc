// AArch64 subs (immediate, shifted register, extended register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF1000041 0x71000041 0xF1000441 0x71000441 0xF11FFC41 0x711FFC41
// EXPECT_WORDS: 0xF13FFC41 0x713FFC41 0xF1400441 0x71400441 0xF17FFC41 0x717FFC41
// EXPECT_WORDS: 0xF1000041 0x71000041 0xF1400483 0xF17FFC83 0x71401C83 0xB10020C5
// EXPECT_WORDS: 0x313FFCC5 0xF10043E0 0x710043E0 0xEB1C03BE 0xEB1C03BF 0xEB030041
// EXPECT_WORDS: 0x6B030041 0xEB0303E1 0xEB030041 0xEB030441 0xEB03FC41 0xEB430441
// EXPECT_WORDS: 0xEB43FC41 0xEB831C41 0xEB83FC41 0x6B037C41 0x6B434041 0x6B837C41
// EXPECT_WORDS: 0xEB230041 0xEB230841 0x6B231041 0xEB232041 0xEB232841 0x6B233041
// EXPECT_WORDS: 0xEB234041 0xEB234841 0x6B235041 0xEB238041 0xEB238841 0x6B239041
// EXPECT_WORDS: 0xEB23A041 0xEB23A841 0x6B23B041 0xEB23C041 0xEB23C841 0x6B23D041
// EXPECT_WORDS: 0xEB236041 0xEB236C41 0xEB23E041 0xEB23EC41 0xEB2363E1 0xEB2373E1
// EXPECT_WORDS: 0x6B2343E1
int main() {
#if defined(__aarch64__)
    asm {
        subs x1, x2, 0
        subs w1, w2, 0
        subs x1, x2, 1
        subs w1, w2, 1
        subs x1, x2, 0x7ff
        subs w1, w2, 0x7ff
        subs x1, x2, 4095
        subs w1, w2, 4095
        subs x1, x2, 1, lsl 12
        subs w1, w2, 1, lsl 12
        subs x1, x2, 4095, lsl 12
        subs w1, w2, 4095, lsl 12
        subs x1, x2, 0, lsl 0
        subs w1, w2, 0, lsl 0
        subs x3, x4, 4096
        subs x3, x4, 0xfff000
        subs w3, w4, 0x7000
        subs x5, x6, -8
        subs w5, w6, -4095
        subs x0, sp, 16
        subs w0, wsp, 16
        subs x30, x29, x28
        subs xzr, x29, x28
        subs x1, x2, x3
        subs w1, w2, w3
        subs x1, xzr, x3
        subs x1, x2, x3, lsl 0
        subs x1, x2, x3, lsl 1
        subs x1, x2, x3, lsl 63
        subs x1, x2, x3, lsr 1
        subs x1, x2, x3, lsr 63
        subs x1, x2, x3, asr 7
        subs x1, x2, x3, asr 63
        subs w1, w2, w3, lsl 31
        subs w1, w2, w3, lsr 16
        subs w1, w2, w3, asr 31
        subs x1, x2, w3, uxtb
        subs x1, x2, w3, uxtb 2
        subs w1, w2, w3, uxtb 4
        subs x1, x2, w3, uxth
        subs x1, x2, w3, uxth 2
        subs w1, w2, w3, uxth 4
        subs x1, x2, w3, uxtw
        subs x1, x2, w3, uxtw 2
        subs w1, w2, w3, uxtw 4
        subs x1, x2, w3, sxtb
        subs x1, x2, w3, sxtb 2
        subs w1, w2, w3, sxtb 4
        subs x1, x2, w3, sxth
        subs x1, x2, w3, sxth 2
        subs w1, w2, w3, sxth 4
        subs x1, x2, w3, sxtw
        subs x1, x2, w3, sxtw 2
        subs w1, w2, w3, sxtw 4
        subs x1, x2, x3, uxtx
        subs x1, x2, x3, uxtx 3
        subs x1, x2, x3, sxtx
        subs x1, x2, x3, sxtx 3
        subs x1, sp, x3
        subs x1, sp, x3, lsl 4
        subs w1, wsp, w3
    }
#endif
    return 0;
}
