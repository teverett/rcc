// ARM ldr loads and stores, every addressing mode.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE5921000 0xE5921004 0xE5121004 0xE5921FFF 0xE5121FFF 0xE7921003
// EXPECT_WORDS: 0xE7121003 0xE7921103 0xE7121023 0xE79210C3 0xE7921FE3 0xE7921063
// EXPECT_WORDS: 0xE5B21004 0xE5321004 0xE7B21003 0xE7321183 0xE4921004 0xE4121004
// EXPECT_WORDS: 0xE4921FFF 0xE6921003 0xE6121003 0xE6921143 0xE6121063 0xE59D1008
// EXPECT_WORDS: 0xE59F1008 0xE59F1000 0xE320F000 0xE320F000 0xE51F100C 0xE49DF004
int main() {
#if defined(__ARMV7A__)
    asm {
        ldr r1, [r2]
        ldr r1, [r2+4]
        ldr r1, [r2-4]
        ldr r1, [r2+4095]
        ldr r1, [r2-4095]
        ldr r1, [r2+r3]
        ldr r1, [r2-r3]
        ldr r1, [r2+r3 lsl 2]
        ldr r1, [r2-r3 lsr 32]
        ldr r1, [r2+r3 asr 1]
        ldr r1, [r2+r3 ror 31]
        ldr r1, [r2+r3 rrx]
        ldr r1, wb [r2+4]
        ldr r1, wb [r2-4]
        ldr r1, wb [r2+r3]
        ldr r1, wb [r2-r3 lsl 3]
        ldr r1, [r2], 4
        ldr r1, [r2], -4
        ldr r1, [r2], 4095
        ldr r1, [r2], r3
        ldr r1, [r2], -r3
        ldr r1, [r2], r3, asr 2
        ldr r1, [r2], -r3, rrx
        ldr r1, [sp+8]
        ldr r1, [pc+8]
        ldr r1, L25
        nop
        L25:
        L26:
        nop
        ldr r1, L26
        ldr pc, [sp], 4
    }
#endif
    return 0;
}
