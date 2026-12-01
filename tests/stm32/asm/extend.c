// Cortex-M3 (ARMv7-M) 'extend' group: sxtb, sxth, uxtb, uxth.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xB248 0xB277 0xFA4F 0xF881 0xFA4F 0xF081 0xFA4F 0xF091 0xFA4F 0xF0A1
// EXPECT_HALFWORDS: 0xFA4F 0xF0B1 0xB248 0xB208 0xB237 0xFA0F 0xF881 0xFA0F 0xF081 0xFA0F
// EXPECT_HALFWORDS: 0xF091 0xFA0F 0xF0A1 0xFA0F 0xF0B1 0xB208 0xB2C8 0xB2F7 0xFA5F 0xF881
// EXPECT_HALFWORDS: 0xFA5F 0xF081 0xFA5F 0xF091 0xFA5F 0xF0A1 0xFA5F 0xF0B1 0xB2C8 0xB288
// EXPECT_HALFWORDS: 0xB2B7 0xFA1F 0xF881 0xFA1F 0xF081 0xFA1F 0xF091 0xFA1F 0xF0A1 0xFA1F
// EXPECT_HALFWORDS: 0xF0B1 0xB288
int main() {
#if defined(__STM32__)
    asm {
        sxtb r0, r1
        sxtb r7, r6
        sxtb r8, r1
        sxtb.w r0, r1
        sxtb r0, r1, ror 8
        sxtb r0, r1, ror 16
        sxtb r0, r1, ror 24
        sxtb r0, r1, ror 0
        sxth r0, r1
        sxth r7, r6
        sxth r8, r1
        sxth.w r0, r1
        sxth r0, r1, ror 8
        sxth r0, r1, ror 16
        sxth r0, r1, ror 24
        sxth r0, r1, ror 0
        uxtb r0, r1
        uxtb r7, r6
        uxtb r8, r1
        uxtb.w r0, r1
        uxtb r0, r1, ror 8
        uxtb r0, r1, ror 16
        uxtb r0, r1, ror 24
        uxtb r0, r1, ror 0
        uxth r0, r1
        uxth r7, r6
        uxth r8, r1
        uxth.w r0, r1
        uxth r0, r1, ror 8
        uxth r0, r1, ror 16
        uxth r0, r1, ror 24
        uxth r0, r1, ror 0
    }
#endif
    return 0;
}
