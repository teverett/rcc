// Cortex-M3 (ARMv7-M) 'preload' group: pld, pli.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xF891 0xF000 0xF891 0xFFFF 0xF811 0xFC01 0xF811 0xFCFF 0xF89D 0xF008
// EXPECT_HALFWORDS: 0xF811 0xF002 0xF811 0xF032 0xF991 0xF000 0xF991 0xFFFF 0xF911 0xFC01
// EXPECT_HALFWORDS: 0xF911 0xFCFF 0xF99D 0xF008 0xF911 0xF002 0xF911 0xF032
int main() {
#if defined(__STM32__)
    asm {
        pld [r1]
        pld [r1+4095]
        pld [r1-1]
        pld [r1-255]
        pld [sp+8]
        pld [r1+r2]
        pld [r1+r2 lsl 3]
        pli [r1]
        pli [r1+4095]
        pli [r1-1]
        pli [r1-255]
        pli [sp+8]
        pli [r1+r2]
        pli [r1+r2 lsl 3]
    }
#endif
    return 0;
}
