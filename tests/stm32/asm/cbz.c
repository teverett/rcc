// Cortex-M3 (ARMv7-M) 'cbz' group: cbnz, cbz.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xB100 0xBF00 0xBF00 0xB907 0xBF00 0xBF00 0xB103 0xBF00 0xBF00 0xB3F1
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBBF1 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
int main() {
#if defined(__STM32__)
    asm {
        cbz r0, cbz_0_L
        nop
        cbz_0_L: nop
        cbnz r7, cbz_1_L
        nop
        cbz_1_L: nop
        cbz r3, cbz_2_L
        nop
        cbz_2_L: nop
        cbz r1, cbz_3_L
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        cbz_3_L: nop
        cbnz r1, cbz_4_L
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        cbz_4_L: nop
    }
#endif
    return 0;
}
