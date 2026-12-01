// AArch64 str (every addressing mode).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF9000041 0xF9000441 0xF93FFC41 0xF90043E1 0xF9000BDF 0xF81FF041
// EXPECT_WORDS: 0xF8100041 0xF8009041 0xF80FF041 0xF81F0C41 0xF80FFC41 0xF8100FE1
// EXPECT_WORDS: 0xF8008441 0xF8100441 0xF80FF7E1 0xF8236841 0xF8237841 0xF8234841
// EXPECT_WORDS: 0xF8235841 0xF823C841 0xF823DBE1 0xF823E841 0xF83FF841 0xF8236841
// EXPECT_WORDS: 0xB9000041 0xB9000441 0xB93FFC41 0xB90043E1 0xB9000BDF 0xB81FF041
// EXPECT_WORDS: 0xB8100041 0xB8005041 0xB80FF041 0xB81F0C41 0xB80FFC41 0xB8100FE1
// EXPECT_WORDS: 0xB8008441 0xB8100441 0xB80FF7E1 0xB8236841 0xB8237841 0xB8234841
// EXPECT_WORDS: 0xB8235841 0xB823C841 0xB823DBE1 0xB823E841 0xB83FF841 0xB8236841
int main() {
#if defined(__aarch64__)
    asm {
        str x1, [x2]
        str x1, [x2+8]
        str x1, [x2+32760]
        str x1, [sp+128]
        str xzr, [x30+16]
        str x1, [x2-1]
        str x1, [x2-256]
        str x1, [x2+9]
        str x1, [x2+255]
        str x1, wb [x2-16]
        str x1, wb [x2+255]
        str x1, wb [sp-256]
        str x1, [x2], 8
        str x1, [x2], -256
        str x1, [sp], 255
        str x1, [x2+x3]
        str x1, [x2+x3 lsl 3]
        str x1, [x2+w3 uxtw]
        str x1, [x2+w3 uxtw 3]
        str x1, [x2+w3 sxtw]
        str x1, [sp+w3 sxtw 3]
        str x1, [x2+x3 sxtx]
        str x1, [x2+xzr sxtx 3]
        str x1, [x2+x3 lsl 0]
        str w1, [x2]
        str w1, [x2+4]
        str w1, [x2+16380]
        str w1, [sp+64]
        str wzr, [x30+8]
        str w1, [x2-1]
        str w1, [x2-256]
        str w1, [x2+5]
        str w1, [x2+255]
        str w1, wb [x2-16]
        str w1, wb [x2+255]
        str w1, wb [sp-256]
        str w1, [x2], 8
        str w1, [x2], -256
        str w1, [sp], 255
        str w1, [x2+x3]
        str w1, [x2+x3 lsl 2]
        str w1, [x2+w3 uxtw]
        str w1, [x2+w3 uxtw 2]
        str w1, [x2+w3 sxtw]
        str w1, [sp+w3 sxtw 2]
        str w1, [x2+x3 sxtx]
        str w1, [x2+xzr sxtx 2]
        str w1, [x2+x3 lsl 0]
    }
#endif
    return 0;
}
