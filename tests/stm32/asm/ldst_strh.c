// Cortex-M3 (ARMv7-M) 'ldst_strh' group: strh.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x8008 0x87F7 0x805A 0x5288 0x5377 0xF8A1 0x8000 0xF8A1 0x0FFF 0xF8A1
// EXPECT_HALFWORDS: 0x0000 0xF8A9 0x0040 0xF8AD 0x0800 0xF821 0x0C01 0xF821 0x0CFF 0xF821
// EXPECT_HALFWORDS: 0x0F04 0xF821 0x0DFF 0xF821 0x0FFF 0xF821 0x0B04 0xF821 0x09FF 0xF821
// EXPECT_HALFWORDS: 0x0BFF 0xF821 0x0012 0xF821 0x0032 0xF821 0x8002 0xF821 0x0002 0xF821
// EXPECT_HALFWORDS: 0x0002 0xBF1C 0x8008 0xF821 0x0C04
int main() {
#if defined(__STM32__)
    asm {
        strh r0, [r1]
        strh r7, [r6+62]
        strh r2, [r3+2]
        strh r0, [r1+r2]
        strh r7, [r6+r5]
        strh r8, [r1]
        strh r0, [r1+4095]
        strh.w r0, [r1]
        strh r0, [r9+64]
        strh r0, [sp+2048]
        strh r0, [r1-1]
        strh r0, [r1-255]
        strh r0, wb [r1+4]
        strh r0, wb [r1-255]
        strh r0, wb [r1+255]
        strh r0, [r1], 4
        strh r0, [r1], -255
        strh r0, [r1], 255
        strh r0, [r1+r2 lsl 1]
        strh r0, [r1+r2 lsl 3]
        strh r8, [r1+r2]
        strh.w r0, [r1+r2]
        strh r0, [r1+r2 lsl 0]
        itt ne
        strhne r0, [r1]
        strhne r0, [r1-4]
    }
#endif
    return 0;
}
