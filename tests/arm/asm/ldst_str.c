// ARM str loads and stores, every addressing mode.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE5821000 0xE5821004 0xE5021004 0xE5821FFF 0xE5021FFF 0xE7821003
// EXPECT_WORDS: 0xE7021003 0xE7821103 0xE7021023 0xE78210C3 0xE7821FE3 0xE7821063
// EXPECT_WORDS: 0xE5A21004 0xE5221004 0xE7A21003 0xE7221183 0xE4821004 0xE4021004
// EXPECT_WORDS: 0xE4821FFF 0xE6821003 0xE6021003 0xE6821143 0xE6021063 0xE58D1008
// EXPECT_WORDS: 0xE58F1008
int main() {
#if defined(__ARMV7A__)
    asm {
        str r1, [r2]
        str r1, [r2+4]
        str r1, [r2-4]
        str r1, [r2+4095]
        str r1, [r2-4095]
        str r1, [r2+r3]
        str r1, [r2-r3]
        str r1, [r2+r3 lsl 2]
        str r1, [r2-r3 lsr 32]
        str r1, [r2+r3 asr 1]
        str r1, [r2+r3 ror 31]
        str r1, [r2+r3 rrx]
        str r1, wb [r2+4]
        str r1, wb [r2-4]
        str r1, wb [r2+r3]
        str r1, wb [r2-r3 lsl 3]
        str r1, [r2], 4
        str r1, [r2], -4
        str r1, [r2], 4095
        str r1, [r2], r3
        str r1, [r2], -r3
        str r1, [r2], r3, asr 2
        str r1, [r2], -r3, rrx
        str r1, [sp+8]
        str r1, [pc+8]
    }
#endif
    return 0;
}
