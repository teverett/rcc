// ARMv7-M conditional B encodings.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/armm.txt).
// EXPECT_HALFWORDS: 0xD000 0xBF00 0xBF00 0xF000 0x8001 0xBF00 0xBF00 0xD100 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xF040 0x8001 0xBF00 0xBF00 0xD200 0xBF00 0xBF00 0xF080 0x8001 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xD300 0xBF00 0xBF00 0xF0C0 0x8001 0xBF00 0xBF00 0xD400 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xF100 0x8001 0xBF00 0xBF00 0xD500 0xBF00 0xBF00 0xF140 0x8001
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xD600 0xBF00 0xBF00 0xF180 0x8001 0xBF00 0xBF00 0xD700
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xF1C0 0x8001 0xBF00 0xBF00 0xD800 0xBF00 0xBF00 0xF200
// EXPECT_HALFWORDS: 0x8001 0xBF00 0xBF00 0xD900 0xBF00 0xBF00 0xF240 0x8001 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xDA00 0xBF00 0xBF00 0xF280 0x8001 0xBF00 0xBF00 0xDB00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xF2C0 0x8001 0xBF00 0xBF00 0xDC00 0xBF00 0xBF00 0xF300 0x8001 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xDD00 0xBF00 0xBF00 0xF340 0x8001 0xBF00 0xBF00 0xBF00 0xD0FD
// EXPECT_HALFWORDS: 0xBF00 0xF47F 0xAFFD 0xBF08 0xE000 0xBF00 0xBF00 0xBF08 0xF000 0xB801
// EXPECT_HALFWORDS: 0xBF00 0xBF00
int main() {
#if defined(__CORTEX_M3__)
    asm {
        beq L0
        nop
        L0: nop
        beq.w L1
        nop
        L1: nop
        bne L2
        nop
        L2: nop
        bne.w L3
        nop
        L3: nop
        bhs L4
        nop
        L4: nop
        bhs.w L5
        nop
        L5: nop
        blo L6
        nop
        L6: nop
        blo.w L7
        nop
        L7: nop
        bmi L8
        nop
        L8: nop
        bmi.w L9
        nop
        L9: nop
        bpl L10
        nop
        L10: nop
        bpl.w L11
        nop
        L11: nop
        bvs L12
        nop
        L12: nop
        bvs.w L13
        nop
        L13: nop
        bvc L14
        nop
        L14: nop
        bvc.w L15
        nop
        L15: nop
        bhi L16
        nop
        L16: nop
        bhi.w L17
        nop
        L17: nop
        bls L18
        nop
        L18: nop
        bls.w L19
        nop
        L19: nop
        bge L20
        nop
        L20: nop
        bge.w L21
        nop
        L21: nop
        blt L22
        nop
        L22: nop
        blt.w L23
        nop
        L23: nop
        bgt L24
        nop
        L24: nop
        bgt.w L25
        nop
        L25: nop
        ble L26
        nop
        L26: nop
        ble.w L27
        nop
        L27: nop
        L28: nop
        beq L28
        L29: nop
        bne.w L29
        it eq
        beq L30
        nop
        L30: nop
        it eq
        beq.w L31
        nop
        L31: nop
    }
#endif
    return 0;
}
