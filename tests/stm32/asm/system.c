// Cortex-M3 (ARMv7-M) 'system' group: bkpt, cpsie, svc, udf.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xDF00 0xDFFF 0xBE00 0xBEFF 0xDE00 0xDEFF 0xF7F0 0xA100 0xF7FF 0xAFFF
// EXPECT_HALFWORDS: 0xF7F0 0xA001 0xB662 0xB661 0xB663 0xB672 0xB671 0xB673
int main() {
#if defined(__STM32__)
    asm {
        svc 0
        svc 255
        bkpt 0
        bkpt 255
        udf 0
        udf 255
        udf.w 256
        udf.w 65535
        udf.w 1
        cpsie i
        cpsie f
        cpsie if
        cpsid i
        cpsid f
        cpsid if
    }
#endif
    return 0;
}
