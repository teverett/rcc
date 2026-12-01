// Cortex-M3 (ARMv7-M) 'dp_rsb' group: negs, rsb, rsbs.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4251 0xBF48 0x4251 0xF1C2 0x0100 0xF1C2 0x0105 0xF1C2 0x21AB 0xF1D9
// EXPECT_HALFWORDS: 0x0801 0xEBC2 0x0103 0xEBD2 0x0103 0xEBC2 0x01C3 0xEBC2 0x0123 0xEBC2
// EXPECT_HALFWORDS: 0x0133 0xF1C1 0x0107 0x4251 0xF1C2 0x0100 0xF1C9 0x0800
int main() {
#if defined(__STM32__)
    asm {
        rsbs r1, r2, 0
        it mi
        rsbmi r1, r2, 0
        rsb r1, r2, 0
        rsb r1, r2, 5
        rsb r1, r2, 0xab00ab00
        rsbs r8, r9, 1
        rsb r1, r2, r3
        rsbs r1, r2, r3
        rsb r1, r2, r3, lsl 3
        rsb r1, r2, r3, asr 32
        rsb r1, r2, r3, rrx
        rsb r1, 7
        negs r1, r2
        neg r1, r2
        neg r8, r9
    }
#endif
    return 0;
}
