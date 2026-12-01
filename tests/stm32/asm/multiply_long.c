// Cortex-M3 (ARMv7-M) 'multiply_long' group: smlal, smull, umlal, umull.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xFB82 0x0103 0xFB8A 0x890B 0xFB8C 0x100E 0xFBA2 0x0103 0xFBAA 0x890B
// EXPECT_HALFWORDS: 0xFBAC 0x100E 0xFBC2 0x0103 0xFBCA 0x890B 0xFBCC 0x100E 0xFBE2 0x0103
// EXPECT_HALFWORDS: 0xFBEA 0x890B 0xFBEC 0x100E
int main() {
#if defined(__STM32__)
    asm {
        smull r0, r1, r2, r3
        smull r8, r9, r10, r11
        smull r1, r0, r12, lr
        umull r0, r1, r2, r3
        umull r8, r9, r10, r11
        umull r1, r0, r12, lr
        smlal r0, r1, r2, r3
        smlal r8, r9, r10, r11
        smlal r1, r0, r12, lr
        umlal r0, r1, r2, r3
        umlal r8, r9, r10, r11
        umlal r1, r0, r12, lr
    }
#endif
    return 0;
}
