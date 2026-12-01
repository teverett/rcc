// Cortex-M3 (ARMv7-M) 'divide' group: sdiv, udiv.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xFB91 0xF0F2 0xFB99 0xF8FA 0xFB90 0xF0F1 0xFBB1 0xF0F2 0xFBB9 0xF8FA
// EXPECT_HALFWORDS: 0xFBB0 0xF0F1
int main() {
#if defined(__STM32__)
    asm {
        sdiv r0, r1, r2
        sdiv r8, r9, r10
        sdiv r0, r1
        udiv r0, r1, r2
        udiv r8, r9, r10
        udiv r0, r1
    }
#endif
    return 0;
}
