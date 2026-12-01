// Cortex-M3 (ARMv7-M) 'ldst_str' group: str.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x6008 0x67F7 0x605A 0x5088 0x5177 0xF8C1 0x8000 0xF8C1 0x0FFF 0xF8C1
// EXPECT_HALFWORDS: 0x0000 0xF8C9 0x0080 0xF8CD 0x0800 0xF841 0x0C01 0xF841 0x0CFF 0xF841
// EXPECT_HALFWORDS: 0x0F04 0xF841 0x0DFF 0xF841 0x0FFF 0xF841 0x0B04 0xF841 0x09FF 0xF841
// EXPECT_HALFWORDS: 0x0BFF 0xF841 0x0012 0xF841 0x0032 0xF841 0x8002 0xF841 0x0002 0xF841
// EXPECT_HALFWORDS: 0x0002 0xBF1C 0x6008 0xF841 0x0C04 0x9000 0x97FF 0x9301
int main() {
#if defined(__STM32__)
    asm {
        str r0, [r1]
        str r7, [r6+124]
        str r2, [r3+4]
        str r0, [r1+r2]
        str r7, [r6+r5]
        str r8, [r1]
        str r0, [r1+4095]
        str.w r0, [r1]
        str r0, [r9+128]
        str r0, [sp+2048]
        str r0, [r1-1]
        str r0, [r1-255]
        str r0, wb [r1+4]
        str r0, wb [r1-255]
        str r0, wb [r1+255]
        str r0, [r1], 4
        str r0, [r1], -255
        str r0, [r1], 255
        str r0, [r1+r2 lsl 1]
        str r0, [r1+r2 lsl 3]
        str r8, [r1+r2]
        str.w r0, [r1+r2]
        str r0, [r1+r2 lsl 0]
        itt ne
        strne r0, [r1]
        strne r0, [r1-4]
        str r0, [sp]
        str r7, [sp+1020]
        str r3, [sp+4]
    }
#endif
    return 0;
}
