// Cortex-M3 (ARMv7-M) 'cond_branch' group: beq, bge, bgt, bhi, bhs, ble, blo, bls, blt, bmi, bne, bpl, bvc, bvs.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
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
// EXPECT_HALFWORDS: 0xD17F 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xF040 0x8081 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xF47F 0xAFFD 0xBF08 0xE000 0xBF00 0xBF00 0xBF08
// EXPECT_HALFWORDS: 0xF000 0xB801 0xBF00 0xBF00
int main() {
#if defined(__STM32__)
    asm {
        beq cond_branch_0_L
        nop
        cond_branch_0_L: nop
        beq.w cond_branch_1_L
        nop
        cond_branch_1_L: nop
        bne cond_branch_2_L
        nop
        cond_branch_2_L: nop
        bne.w cond_branch_3_L
        nop
        cond_branch_3_L: nop
        bhs cond_branch_4_L
        nop
        cond_branch_4_L: nop
        bhs.w cond_branch_5_L
        nop
        cond_branch_5_L: nop
        blo cond_branch_6_L
        nop
        cond_branch_6_L: nop
        blo.w cond_branch_7_L
        nop
        cond_branch_7_L: nop
        bmi cond_branch_8_L
        nop
        cond_branch_8_L: nop
        bmi.w cond_branch_9_L
        nop
        cond_branch_9_L: nop
        bpl cond_branch_10_L
        nop
        cond_branch_10_L: nop
        bpl.w cond_branch_11_L
        nop
        cond_branch_11_L: nop
        bvs cond_branch_12_L
        nop
        cond_branch_12_L: nop
        bvs.w cond_branch_13_L
        nop
        cond_branch_13_L: nop
        bvc cond_branch_14_L
        nop
        cond_branch_14_L: nop
        bvc.w cond_branch_15_L
        nop
        cond_branch_15_L: nop
        bhi cond_branch_16_L
        nop
        cond_branch_16_L: nop
        bhi.w cond_branch_17_L
        nop
        cond_branch_17_L: nop
        bls cond_branch_18_L
        nop
        cond_branch_18_L: nop
        bls.w cond_branch_19_L
        nop
        cond_branch_19_L: nop
        bge cond_branch_20_L
        nop
        cond_branch_20_L: nop
        bge.w cond_branch_21_L
        nop
        cond_branch_21_L: nop
        blt cond_branch_22_L
        nop
        cond_branch_22_L: nop
        blt.w cond_branch_23_L
        nop
        cond_branch_23_L: nop
        bgt cond_branch_24_L
        nop
        cond_branch_24_L: nop
        bgt.w cond_branch_25_L
        nop
        cond_branch_25_L: nop
        ble cond_branch_26_L
        nop
        cond_branch_26_L: nop
        ble.w cond_branch_27_L
        nop
        cond_branch_27_L: nop
        cond_branch_28_L: nop
        beq cond_branch_28_L
        bne cond_branch_29_L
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
        nop
        nop
        cond_branch_29_L: nop
        bne cond_branch_30_L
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
        nop
        nop
        nop
        cond_branch_30_L: nop
        cond_branch_31_L: nop
        bne.w cond_branch_31_L
        it eq
        beq cond_branch_32_L
        nop
        cond_branch_32_L: nop
        it eq
        beq.w cond_branch_33_L
        nop
        cond_branch_33_L: nop
    }
#endif
    return 0;
}
