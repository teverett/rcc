// AArch64 ldrh/strh/ldrsh.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x79400041 0x79400441 0x797FFC41 0x794043E1 0x79400BDF 0x785FF041
// EXPECT_WORDS: 0x78500041 0x78403041 0x784FF041 0x785F0C41 0x784FFC41 0x78500FE1
// EXPECT_WORDS: 0x78408441 0x78500441 0x784FF7E1 0x78636841 0x78637841 0x78634841
// EXPECT_WORDS: 0x78635841 0x7863C841 0x7863DBE1 0x7863E841 0x787FF841 0x78636841
// EXPECT_WORDS: 0x79000041 0x79000441 0x793FFC41 0x790043E1 0x79000BDF 0x781FF041
// EXPECT_WORDS: 0x78100041 0x78003041 0x780FF041 0x781F0C41 0x780FFC41 0x78100FE1
// EXPECT_WORDS: 0x78008441 0x78100441 0x780FF7E1 0x78236841 0x78237841 0x78234841
// EXPECT_WORDS: 0x78235841 0x7823C841 0x7823DBE1 0x7823E841 0x783FF841 0x78236841
// EXPECT_WORDS: 0x79800041 0x79800441 0x79BFFC41 0x798043E1 0x79800BDF 0x789FF041
// EXPECT_WORDS: 0x78900041 0x78803041 0x788FF041 0x789F0C41 0x788FFC41 0x78900FE1
// EXPECT_WORDS: 0x78808441 0x78900441 0x788FF7E1 0x78A36841 0x78A37841 0x78A34841
// EXPECT_WORDS: 0x78A35841 0x78A3C841 0x78A3DBE1 0x78A3E841 0x78BFF841 0x78A36841
// EXPECT_WORDS: 0x79C00041 0x79C00441 0x79FFFC41 0x79C043E1 0x79C00BDF 0x78DFF041
// EXPECT_WORDS: 0x78D00041 0x78C03041 0x78CFF041 0x78DF0C41 0x78CFFC41 0x78D00FE1
// EXPECT_WORDS: 0x78C08441 0x78D00441 0x78CFF7E1 0x78E36841 0x78E37841 0x78E34841
// EXPECT_WORDS: 0x78E35841 0x78E3C841 0x78E3DBE1 0x78E3E841 0x78FFF841 0x78E36841
int main() {
#if defined(__aarch64__)
    asm {
        ldrh w1, [x2]
        ldrh w1, [x2+2]
        ldrh w1, [x2+8190]
        ldrh w1, [sp+32]
        ldrh wzr, [x30+4]
        ldrh w1, [x2-1]
        ldrh w1, [x2-256]
        ldrh w1, [x2+3]
        ldrh w1, [x2+255]
        ldrh w1, wb [x2-16]
        ldrh w1, wb [x2+255]
        ldrh w1, wb [sp-256]
        ldrh w1, [x2], 8
        ldrh w1, [x2], -256
        ldrh w1, [sp], 255
        ldrh w1, [x2+x3]
        ldrh w1, [x2+x3 lsl 1]
        ldrh w1, [x2+w3 uxtw]
        ldrh w1, [x2+w3 uxtw 1]
        ldrh w1, [x2+w3 sxtw]
        ldrh w1, [sp+w3 sxtw 1]
        ldrh w1, [x2+x3 sxtx]
        ldrh w1, [x2+xzr sxtx 1]
        ldrh w1, [x2+x3 lsl 0]
        strh w1, [x2]
        strh w1, [x2+2]
        strh w1, [x2+8190]
        strh w1, [sp+32]
        strh wzr, [x30+4]
        strh w1, [x2-1]
        strh w1, [x2-256]
        strh w1, [x2+3]
        strh w1, [x2+255]
        strh w1, wb [x2-16]
        strh w1, wb [x2+255]
        strh w1, wb [sp-256]
        strh w1, [x2], 8
        strh w1, [x2], -256
        strh w1, [sp], 255
        strh w1, [x2+x3]
        strh w1, [x2+x3 lsl 1]
        strh w1, [x2+w3 uxtw]
        strh w1, [x2+w3 uxtw 1]
        strh w1, [x2+w3 sxtw]
        strh w1, [sp+w3 sxtw 1]
        strh w1, [x2+x3 sxtx]
        strh w1, [x2+xzr sxtx 1]
        strh w1, [x2+x3 lsl 0]
        ldrsh x1, [x2]
        ldrsh x1, [x2+2]
        ldrsh x1, [x2+8190]
        ldrsh x1, [sp+32]
        ldrsh xzr, [x30+4]
        ldrsh x1, [x2-1]
        ldrsh x1, [x2-256]
        ldrsh x1, [x2+3]
        ldrsh x1, [x2+255]
        ldrsh x1, wb [x2-16]
        ldrsh x1, wb [x2+255]
        ldrsh x1, wb [sp-256]
        ldrsh x1, [x2], 8
        ldrsh x1, [x2], -256
        ldrsh x1, [sp], 255
        ldrsh x1, [x2+x3]
        ldrsh x1, [x2+x3 lsl 1]
        ldrsh x1, [x2+w3 uxtw]
        ldrsh x1, [x2+w3 uxtw 1]
        ldrsh x1, [x2+w3 sxtw]
        ldrsh x1, [sp+w3 sxtw 1]
        ldrsh x1, [x2+x3 sxtx]
        ldrsh x1, [x2+xzr sxtx 1]
        ldrsh x1, [x2+x3 lsl 0]
        ldrsh w1, [x2]
        ldrsh w1, [x2+2]
        ldrsh w1, [x2+8190]
        ldrsh w1, [sp+32]
        ldrsh wzr, [x30+4]
        ldrsh w1, [x2-1]
        ldrsh w1, [x2-256]
        ldrsh w1, [x2+3]
        ldrsh w1, [x2+255]
        ldrsh w1, wb [x2-16]
        ldrsh w1, wb [x2+255]
        ldrsh w1, wb [sp-256]
        ldrsh w1, [x2], 8
        ldrsh w1, [x2], -256
        ldrsh w1, [sp], 255
        ldrsh w1, [x2+x3]
        ldrsh w1, [x2+x3 lsl 1]
        ldrsh w1, [x2+w3 uxtw]
        ldrsh w1, [x2+w3 uxtw 1]
        ldrsh w1, [x2+w3 sxtw]
        ldrsh w1, [sp+w3 sxtw 1]
        ldrsh w1, [x2+x3 sxtx]
        ldrsh w1, [x2+xzr sxtx 1]
        ldrsh w1, [x2+x3 lsl 0]
    }
#endif
    return 0;
}
