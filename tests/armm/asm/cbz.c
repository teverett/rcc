// ARMv7-M CBZ/CBNZ encodings.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/armm.txt).
// EXPECT_HALFWORDS: 0xB100 0xBF00 0xBF00 0xB907 0xBF00 0xBF00 0xB103 0xBF00 0xBF00
int main() {
#if defined(__CORTEX_M3__)
    asm {
        cbz r0, L0
        nop
        L0: nop
        cbnz r7, L1
        nop
        L1: nop
        cbz r3, L2
        nop
        L2: nop
    }
#endif
    return 0;
}
