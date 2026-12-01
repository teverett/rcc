// Cortex-M3 (ARMv7-M) 'ldst_ldrh' group: ldrh.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x8808 0x8FF7 0x885A 0x5A88 0x5B77 0xF8B1 0x8000 0xF8B1 0x0FFF 0xF8B1
// EXPECT_HALFWORDS: 0x0000 0xF8B9 0x0040 0xF8BD 0x0800 0xF831 0x0C01 0xF831 0x0CFF 0xF831
// EXPECT_HALFWORDS: 0x0F04 0xF831 0x0DFF 0xF831 0x0FFF 0xF831 0x0B04 0xF831 0x09FF 0xF831
// EXPECT_HALFWORDS: 0x0BFF 0xF831 0x0012 0xF831 0x0032 0xF831 0x8002 0xF831 0x0002 0xF831
// EXPECT_HALFWORDS: 0x0002 0xBF1C 0x8808 0xF831 0x0C04 0xF8BF 0x0008 0xF83F 0x0008 0xF8BF
// EXPECT_HALFWORDS: 0x8FFF
int main() {
#if defined(__STM32__)
    asm {
        ldrh r0, [r1]
        ldrh r7, [r6+62]
        ldrh r2, [r3+2]
        ldrh r0, [r1+r2]
        ldrh r7, [r6+r5]
        ldrh r8, [r1]
        ldrh r0, [r1+4095]
        ldrh.w r0, [r1]
        ldrh r0, [r9+64]
        ldrh r0, [sp+2048]
        ldrh r0, [r1-1]
        ldrh r0, [r1-255]
        ldrh r0, wb [r1+4]
        ldrh r0, wb [r1-255]
        ldrh r0, wb [r1+255]
        ldrh r0, [r1], 4
        ldrh r0, [r1], -255
        ldrh r0, [r1], 255
        ldrh r0, [r1+r2 lsl 1]
        ldrh r0, [r1+r2 lsl 3]
        ldrh r8, [r1+r2]
        ldrh.w r0, [r1+r2]
        ldrh r0, [r1+r2 lsl 0]
        itt ne
        ldrhne r0, [r1]
        ldrhne r0, [r1-4]
        ldrh.w r0, [pc+8]
        ldrh r0, [pc-8]
        ldrh r8, [pc+4095]
    }
#endif
    return 0;
}
