// Cortex-M3 (ARMv7-M) 'ldst_ldr' group: ldr.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x6808 0x6FF7 0x685A 0x5888 0x5977 0xF8D1 0x8000 0xF8D1 0x0FFF 0xF8D1
// EXPECT_HALFWORDS: 0x0000 0xF8D9 0x0080 0xF8DD 0x0800 0xF851 0x0C01 0xF851 0x0CFF 0xF851
// EXPECT_HALFWORDS: 0x0F04 0xF851 0x0DFF 0xF851 0x0FFF 0xF851 0x0B04 0xF851 0x09FF 0xF851
// EXPECT_HALFWORDS: 0x0BFF 0xF851 0x0012 0xF851 0x0032 0xF851 0x8002 0xF851 0x0002 0xF851
// EXPECT_HALFWORDS: 0x0002 0xBF1C 0x6808 0xF851 0x0C04 0xF8DF 0x0008 0xF85F 0x0008 0xF8DF
// EXPECT_HALFWORDS: 0x8FFF 0x9800 0x9FFF 0x9B01 0xF8D0 0xF000 0xF8D1 0xD004 0x4802 0x4FFF
int main() {
#if defined(__STM32__)
    asm {
        ldr r0, [r1]
        ldr r7, [r6+124]
        ldr r2, [r3+4]
        ldr r0, [r1+r2]
        ldr r7, [r6+r5]
        ldr r8, [r1]
        ldr r0, [r1+4095]
        ldr.w r0, [r1]
        ldr r0, [r9+128]
        ldr r0, [sp+2048]
        ldr r0, [r1-1]
        ldr r0, [r1-255]
        ldr r0, wb [r1+4]
        ldr r0, wb [r1-255]
        ldr r0, wb [r1+255]
        ldr r0, [r1], 4
        ldr r0, [r1], -255
        ldr r0, [r1], 255
        ldr r0, [r1+r2 lsl 1]
        ldr r0, [r1+r2 lsl 3]
        ldr r8, [r1+r2]
        ldr.w r0, [r1+r2]
        ldr r0, [r1+r2 lsl 0]
        itt ne
        ldrne r0, [r1]
        ldrne r0, [r1-4]
        ldr.w r0, [pc+8]
        ldr r0, [pc-8]
        ldr r8, [pc+4095]
        ldr r0, [sp]
        ldr r7, [sp+1020]
        ldr r3, [sp+4]
        ldr pc, [r0]
        ldr sp, [r1+4]
        ldr r0, [pc+8]
        ldr r7, [pc+1020]
    }
#endif
    return 0;
}
