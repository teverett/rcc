// AArch64 ldrb/strb/ldrsb.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x39400041 0x39400441 0x397FFC41 0x394043E1 0x39400BDF 0x385FF041
// EXPECT_WORDS: 0x38500041 0x385F0C41 0x384FFC41 0x38500FE1 0x38408441 0x38500441
// EXPECT_WORDS: 0x384FF7E1 0x38636841 0x38637841 0x38634841 0x38635841 0x3863C841
// EXPECT_WORDS: 0x3863DBE1 0x3863E841 0x387FF841 0x39000041 0x39000441 0x393FFC41
// EXPECT_WORDS: 0x390043E1 0x39000BDF 0x381FF041 0x38100041 0x381F0C41 0x380FFC41
// EXPECT_WORDS: 0x38100FE1 0x38008441 0x38100441 0x380FF7E1 0x38236841 0x38237841
// EXPECT_WORDS: 0x38234841 0x38235841 0x3823C841 0x3823DBE1 0x3823E841 0x383FF841
// EXPECT_WORDS: 0x39800041 0x39800441 0x39BFFC41 0x398043E1 0x39800BDF 0x389FF041
// EXPECT_WORDS: 0x38900041 0x389F0C41 0x388FFC41 0x38900FE1 0x38808441 0x38900441
// EXPECT_WORDS: 0x388FF7E1 0x38A36841 0x38A37841 0x38A34841 0x38A35841 0x38A3C841
// EXPECT_WORDS: 0x38A3DBE1 0x38A3E841 0x38BFF841 0x39C00041 0x39C00441 0x39FFFC41
// EXPECT_WORDS: 0x39C043E1 0x39C00BDF 0x38DFF041 0x38D00041 0x38DF0C41 0x38CFFC41
// EXPECT_WORDS: 0x38D00FE1 0x38C08441 0x38D00441 0x38CFF7E1 0x38E36841 0x38E37841
// EXPECT_WORDS: 0x38E34841 0x38E35841 0x38E3C841 0x38E3DBE1 0x38E3E841 0x38FFF841
int main() {
#if defined(__aarch64__)
    asm {
        ldrb w1, [x2]
        ldrb w1, [x2+1]
        ldrb w1, [x2+4095]
        ldrb w1, [sp+16]
        ldrb wzr, [x30+2]
        ldrb w1, [x2-1]
        ldrb w1, [x2-256]
        ldrb w1, wb [x2-16]
        ldrb w1, wb [x2+255]
        ldrb w1, wb [sp-256]
        ldrb w1, [x2], 8
        ldrb w1, [x2], -256
        ldrb w1, [sp], 255
        ldrb w1, [x2+x3]
        ldrb w1, [x2+x3 lsl 0]
        ldrb w1, [x2+w3 uxtw]
        ldrb w1, [x2+w3 uxtw 0]
        ldrb w1, [x2+w3 sxtw]
        ldrb w1, [sp+w3 sxtw 0]
        ldrb w1, [x2+x3 sxtx]
        ldrb w1, [x2+xzr sxtx 0]
        strb w1, [x2]
        strb w1, [x2+1]
        strb w1, [x2+4095]
        strb w1, [sp+16]
        strb wzr, [x30+2]
        strb w1, [x2-1]
        strb w1, [x2-256]
        strb w1, wb [x2-16]
        strb w1, wb [x2+255]
        strb w1, wb [sp-256]
        strb w1, [x2], 8
        strb w1, [x2], -256
        strb w1, [sp], 255
        strb w1, [x2+x3]
        strb w1, [x2+x3 lsl 0]
        strb w1, [x2+w3 uxtw]
        strb w1, [x2+w3 uxtw 0]
        strb w1, [x2+w3 sxtw]
        strb w1, [sp+w3 sxtw 0]
        strb w1, [x2+x3 sxtx]
        strb w1, [x2+xzr sxtx 0]
        ldrsb x1, [x2]
        ldrsb x1, [x2+1]
        ldrsb x1, [x2+4095]
        ldrsb x1, [sp+16]
        ldrsb xzr, [x30+2]
        ldrsb x1, [x2-1]
        ldrsb x1, [x2-256]
        ldrsb x1, wb [x2-16]
        ldrsb x1, wb [x2+255]
        ldrsb x1, wb [sp-256]
        ldrsb x1, [x2], 8
        ldrsb x1, [x2], -256
        ldrsb x1, [sp], 255
        ldrsb x1, [x2+x3]
        ldrsb x1, [x2+x3 lsl 0]
        ldrsb x1, [x2+w3 uxtw]
        ldrsb x1, [x2+w3 uxtw 0]
        ldrsb x1, [x2+w3 sxtw]
        ldrsb x1, [sp+w3 sxtw 0]
        ldrsb x1, [x2+x3 sxtx]
        ldrsb x1, [x2+xzr sxtx 0]
        ldrsb w1, [x2]
        ldrsb w1, [x2+1]
        ldrsb w1, [x2+4095]
        ldrsb w1, [sp+16]
        ldrsb wzr, [x30+2]
        ldrsb w1, [x2-1]
        ldrsb w1, [x2-256]
        ldrsb w1, wb [x2-16]
        ldrsb w1, wb [x2+255]
        ldrsb w1, wb [sp-256]
        ldrsb w1, [x2], 8
        ldrsb w1, [x2], -256
        ldrsb w1, [sp], 255
        ldrsb w1, [x2+x3]
        ldrsb w1, [x2+x3 lsl 0]
        ldrsb w1, [x2+w3 uxtw]
        ldrsb w1, [x2+w3 uxtw 0]
        ldrsb w1, [x2+w3 sxtw]
        ldrsb w1, [sp+w3 sxtw 0]
        ldrsb w1, [x2+x3 sxtx]
        ldrsb w1, [x2+xzr sxtx 0]
    }
#endif
    return 0;
}
