// AArch64 ldrsw.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xB9800041 0xB9800441 0xB9BFFC41 0xB98043E1 0xB9800BDF 0xB89FF041
// EXPECT_WORDS: 0xB8900041 0xB8805041 0xB88FF041 0xB89F0C41 0xB88FFC41 0xB8900FE1
// EXPECT_WORDS: 0xB8808441 0xB8900441 0xB88FF7E1 0xB8A36841 0xB8A37841 0xB8A34841
// EXPECT_WORDS: 0xB8A35841 0xB8A3C841 0xB8A3DBE1 0xB8A3E841 0xB8BFF841 0xB8A36841
// EXPECT_WORDS: 0x98000041 0xD503201F 0xD503201F 0x98FFFFE1
int main() {
#if defined(__aarch64__)
    asm {
        ldrsw x1, [x2]
        ldrsw x1, [x2+4]
        ldrsw x1, [x2+16380]
        ldrsw x1, [sp+64]
        ldrsw xzr, [x30+8]
        ldrsw x1, [x2-1]
        ldrsw x1, [x2-256]
        ldrsw x1, [x2+5]
        ldrsw x1, [x2+255]
        ldrsw x1, wb [x2-16]
        ldrsw x1, wb [x2+255]
        ldrsw x1, wb [sp-256]
        ldrsw x1, [x2], 8
        ldrsw x1, [x2], -256
        ldrsw x1, [sp], 255
        ldrsw x1, [x2+x3]
        ldrsw x1, [x2+x3 lsl 2]
        ldrsw x1, [x2+w3 uxtw]
        ldrsw x1, [x2+w3 uxtw 2]
        ldrsw x1, [x2+w3 sxtw]
        ldrsw x1, [sp+w3 sxtw 2]
        ldrsw x1, [x2+x3 sxtx]
        ldrsw x1, [x2+xzr sxtx 2]
        ldrsw x1, [x2+x3 lsl 0]
        ldrsw x1, T24
        nop
        T24:
        T25:
        nop
        ldrsw x1, T25
    }
#endif
    return 0;
}
