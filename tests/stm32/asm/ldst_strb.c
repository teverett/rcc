// Cortex-M3 (ARMv7-M) 'ldst_strb' group: strb.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x7008 0x77F7 0x705A 0x5488 0x5577 0xF881 0x8000 0xF881 0x0FFF 0xF881
// EXPECT_HALFWORDS: 0x0000 0xF889 0x0020 0xF88D 0x0800 0xF801 0x0C01 0xF801 0x0CFF 0xF801
// EXPECT_HALFWORDS: 0x0F04 0xF801 0x0DFF 0xF801 0x0FFF 0xF801 0x0B04 0xF801 0x09FF 0xF801
// EXPECT_HALFWORDS: 0x0BFF 0xF801 0x0012 0xF801 0x0032 0xF801 0x8002 0xF801 0x0002 0xF801
// EXPECT_HALFWORDS: 0x0002 0xBF1C 0x7008 0xF801 0x0C04
int main() {
#if defined(__STM32__)
    asm {
        strb r0, [r1]
        strb r7, [r6+31]
        strb r2, [r3+1]
        strb r0, [r1+r2]
        strb r7, [r6+r5]
        strb r8, [r1]
        strb r0, [r1+4095]
        strb.w r0, [r1]
        strb r0, [r9+32]
        strb r0, [sp+2048]
        strb r0, [r1-1]
        strb r0, [r1-255]
        strb r0, wb [r1+4]
        strb r0, wb [r1-255]
        strb r0, wb [r1+255]
        strb r0, [r1], 4
        strb r0, [r1], -255
        strb r0, [r1], 255
        strb r0, [r1+r2 lsl 1]
        strb r0, [r1+r2 lsl 3]
        strb r8, [r1+r2]
        strb.w r0, [r1+r2]
        strb r0, [r1+r2 lsl 0]
        itt ne
        strbne r0, [r1]
        strbne r0, [r1-4]
    }
#endif
    return 0;
}
