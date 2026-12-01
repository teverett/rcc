// ARMv7-M B/BL/BX/BLX encodings.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/armm.txt).
// EXPECT_HALFWORDS: 0xE000 0xBF00 0xBF00 0xBF00 0xE7FD 0xE7FE 0xF000 0xB801 0xBF00 0xF7FF
// EXPECT_HALFWORDS: 0xBFFB 0xF000 0xF801 0xBF00 0xBF00 0xBF00 0xF7FF 0xFFFD 0x4700 0x4770
// EXPECT_HALFWORDS: 0x4740 0x4780 0x47F0 0x47C0 0xBF08 0x4770
int main() {
#if defined(__CORTEX_M3__)
    asm {
        b L0
        nop
        L0: nop
        L1: nop
        b L1
        L2: b L2
        L3: b.w M3
        nop
        M3: b.w L3
        bl L4
        nop
        L4: nop
        L5: nop
        bl L5
        bx r0
        bx lr
        bx r8
        blx r0
        blx lr
        blx r8
        it eq
        bxeq lr
    }
#endif
    return 0;
}
