// Cortex-M3 (ARMv7-M) 'ldst_ldrsb' group: ldrsb.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x5688 0x5777 0xF991 0x8000 0xF991 0x0FFF 0xF991 0x0000 0xF999 0x0020
// EXPECT_HALFWORDS: 0xF99D 0x0800 0xF911 0x0C01 0xF911 0x0CFF 0xF911 0x0F04 0xF911 0x0DFF
// EXPECT_HALFWORDS: 0xF911 0x0FFF 0xF911 0x0B04 0xF911 0x09FF 0xF911 0x0BFF 0xF911 0x0012
// EXPECT_HALFWORDS: 0xF911 0x0032 0xF911 0x8002 0xF911 0x0002 0xF911 0x0002 0xBF1C 0xF991
// EXPECT_HALFWORDS: 0x0000 0xF911 0x0C04 0xF99F 0x0008 0xF91F 0x0008 0xF99F 0x8FFF
int main() {
#if defined(__STM32__)
    asm {
        ldrsb r0, [r1+r2]
        ldrsb r7, [r6+r5]
        ldrsb r8, [r1]
        ldrsb r0, [r1+4095]
        ldrsb.w r0, [r1]
        ldrsb r0, [r9+32]
        ldrsb r0, [sp+2048]
        ldrsb r0, [r1-1]
        ldrsb r0, [r1-255]
        ldrsb r0, wb [r1+4]
        ldrsb r0, wb [r1-255]
        ldrsb r0, wb [r1+255]
        ldrsb r0, [r1], 4
        ldrsb r0, [r1], -255
        ldrsb r0, [r1], 255
        ldrsb r0, [r1+r2 lsl 1]
        ldrsb r0, [r1+r2 lsl 3]
        ldrsb r8, [r1+r2]
        ldrsb.w r0, [r1+r2]
        ldrsb r0, [r1+r2 lsl 0]
        itt ne
        ldrsbne r0, [r1]
        ldrsbne r0, [r1-4]
        ldrsb.w r0, [pc+8]
        ldrsb r0, [pc-8]
        ldrsb r8, [pc+4095]
    }
#endif
    return 0;
}
