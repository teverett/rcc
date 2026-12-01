// Cortex-M3 (ARMv7-M) 'ldst_ldrsh' group: ldrsh.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x5E88 0x5F77 0xF9B1 0x8000 0xF9B1 0x0FFF 0xF9B1 0x0000 0xF9B9 0x0040
// EXPECT_HALFWORDS: 0xF9BD 0x0800 0xF931 0x0C01 0xF931 0x0CFF 0xF931 0x0F04 0xF931 0x0DFF
// EXPECT_HALFWORDS: 0xF931 0x0FFF 0xF931 0x0B04 0xF931 0x09FF 0xF931 0x0BFF 0xF931 0x0012
// EXPECT_HALFWORDS: 0xF931 0x0032 0xF931 0x8002 0xF931 0x0002 0xF931 0x0002 0xBF1C 0xF9B1
// EXPECT_HALFWORDS: 0x0000 0xF931 0x0C04 0xF9BF 0x0008 0xF93F 0x0008 0xF9BF 0x8FFF
int main() {
#if defined(__STM32__)
    asm {
        ldrsh r0, [r1+r2]
        ldrsh r7, [r6+r5]
        ldrsh r8, [r1]
        ldrsh r0, [r1+4095]
        ldrsh.w r0, [r1]
        ldrsh r0, [r9+64]
        ldrsh r0, [sp+2048]
        ldrsh r0, [r1-1]
        ldrsh r0, [r1-255]
        ldrsh r0, wb [r1+4]
        ldrsh r0, wb [r1-255]
        ldrsh r0, wb [r1+255]
        ldrsh r0, [r1], 4
        ldrsh r0, [r1], -255
        ldrsh r0, [r1], 255
        ldrsh r0, [r1+r2 lsl 1]
        ldrsh r0, [r1+r2 lsl 3]
        ldrsh r8, [r1+r2]
        ldrsh.w r0, [r1+r2]
        ldrsh r0, [r1+r2 lsl 0]
        itt ne
        ldrshne r0, [r1]
        ldrshne r0, [r1-4]
        ldrsh.w r0, [pc+8]
        ldrsh r0, [pc-8]
        ldrsh r8, [pc+4095]
    }
#endif
    return 0;
}
