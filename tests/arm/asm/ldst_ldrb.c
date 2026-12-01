// ARM ldrb loads and stores, every addressing mode.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE5D21000 0xE5D21004 0xE5521004 0xE5D21FFF 0xE5521FFF 0xE7D21003
// EXPECT_WORDS: 0xE7521003 0xE7D21103 0xE7521023 0xE7D210C3 0xE7D21FE3 0xE7D21063
// EXPECT_WORDS: 0xE5F21004 0xE5721004 0xE7F21003 0xE7721183 0xE4D21004 0xE4521004
// EXPECT_WORDS: 0xE4D21FFF 0xE6D21003 0xE6521003 0xE6D21143 0xE6521063 0xE5DD1008
// EXPECT_WORDS: 0xE5DF1008 0xE5DF1000 0xE320F000 0xE320F000 0xE55F100C
int main() {
#if defined(__ARMV7A__)
    asm {
        ldrb r1, [r2]
        ldrb r1, [r2+4]
        ldrb r1, [r2-4]
        ldrb r1, [r2+4095]
        ldrb r1, [r2-4095]
        ldrb r1, [r2+r3]
        ldrb r1, [r2-r3]
        ldrb r1, [r2+r3 lsl 2]
        ldrb r1, [r2-r3 lsr 32]
        ldrb r1, [r2+r3 asr 1]
        ldrb r1, [r2+r3 ror 31]
        ldrb r1, [r2+r3 rrx]
        ldrb r1, wb [r2+4]
        ldrb r1, wb [r2-4]
        ldrb r1, wb [r2+r3]
        ldrb r1, wb [r2-r3 lsl 3]
        ldrb r1, [r2], 4
        ldrb r1, [r2], -4
        ldrb r1, [r2], 4095
        ldrb r1, [r2], r3
        ldrb r1, [r2], -r3
        ldrb r1, [r2], r3, asr 2
        ldrb r1, [r2], -r3, rrx
        ldrb r1, [sp+8]
        ldrb r1, [pc+8]
        ldrb r1, L25
        nop
        L25:
        L26:
        nop
        ldrb r1, L26
    }
#endif
    return 0;
}
