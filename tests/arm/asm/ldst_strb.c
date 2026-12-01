// ARM strb loads and stores, every addressing mode.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE5C21000 0xE5C21004 0xE5421004 0xE5C21FFF 0xE5421FFF 0xE7C21003
// EXPECT_WORDS: 0xE7421003 0xE7C21103 0xE7421023 0xE7C210C3 0xE7C21FE3 0xE7C21063
// EXPECT_WORDS: 0xE5E21004 0xE5621004 0xE7E21003 0xE7621183 0xE4C21004 0xE4421004
// EXPECT_WORDS: 0xE4C21FFF 0xE6C21003 0xE6421003 0xE6C21143 0xE6421063 0xE5CD1008
// EXPECT_WORDS: 0xE5CF1008
int main() {
#if defined(__ARMV7A__)
    asm {
        strb r1, [r2]
        strb r1, [r2+4]
        strb r1, [r2-4]
        strb r1, [r2+4095]
        strb r1, [r2-4095]
        strb r1, [r2+r3]
        strb r1, [r2-r3]
        strb r1, [r2+r3 lsl 2]
        strb r1, [r2-r3 lsr 32]
        strb r1, [r2+r3 asr 1]
        strb r1, [r2+r3 ror 31]
        strb r1, [r2+r3 rrx]
        strb r1, wb [r2+4]
        strb r1, wb [r2-4]
        strb r1, wb [r2+r3]
        strb r1, wb [r2-r3 lsl 3]
        strb r1, [r2], 4
        strb r1, [r2], -4
        strb r1, [r2], 4095
        strb r1, [r2], r3
        strb r1, [r2], -r3
        strb r1, [r2], r3, asr 2
        strb r1, [r2], -r3, rrx
        strb r1, [sp+8]
        strb r1, [pc+8]
    }
#endif
    return 0;
}
