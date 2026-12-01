// Cortex-M3 (ARMv7-M) 'ldst_ldrb' group: ldrb.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x7808 0x7FF7 0x785A 0x5C88 0x5D77 0xF891 0x8000 0xF891 0x0FFF 0xF891
// EXPECT_HALFWORDS: 0x0000 0xF899 0x0020 0xF89D 0x0800 0xF811 0x0C01 0xF811 0x0CFF 0xF811
// EXPECT_HALFWORDS: 0x0F04 0xF811 0x0DFF 0xF811 0x0FFF 0xF811 0x0B04 0xF811 0x09FF 0xF811
// EXPECT_HALFWORDS: 0x0BFF 0xF811 0x0012 0xF811 0x0032 0xF811 0x8002 0xF811 0x0002 0xF811
// EXPECT_HALFWORDS: 0x0002 0xBF1C 0x7808 0xF811 0x0C04 0xF89F 0x0008 0xF81F 0x0008 0xF89F
// EXPECT_HALFWORDS: 0x8FFF
int main() {
#if defined(__STM32__)
    asm {
        ldrb r0, [r1]
        ldrb r7, [r6+31]
        ldrb r2, [r3+1]
        ldrb r0, [r1+r2]
        ldrb r7, [r6+r5]
        ldrb r8, [r1]
        ldrb r0, [r1+4095]
        ldrb.w r0, [r1]
        ldrb r0, [r9+32]
        ldrb r0, [sp+2048]
        ldrb r0, [r1-1]
        ldrb r0, [r1-255]
        ldrb r0, wb [r1+4]
        ldrb r0, wb [r1-255]
        ldrb r0, wb [r1+255]
        ldrb r0, [r1], 4
        ldrb r0, [r1], -255
        ldrb r0, [r1], 255
        ldrb r0, [r1+r2 lsl 1]
        ldrb r0, [r1+r2 lsl 3]
        ldrb r8, [r1+r2]
        ldrb.w r0, [r1+r2]
        ldrb r0, [r1+r2 lsl 0]
        itt ne
        ldrbne r0, [r1]
        ldrbne r0, [r1-4]
        ldrb.w r0, [pc+8]
        ldrb r0, [pc-8]
        ldrb r8, [pc+4095]
    }
#endif
    return 0;
}
