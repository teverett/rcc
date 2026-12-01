// Cortex-M3 (ARMv7-M) 'dp_adc' group: adc, adcs.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4151 0x417B 0xBF08 0x4151 0x416C 0xEB42 0x0103 0xEB4E 0x0C08 0xEB41
// EXPECT_HALFWORDS: 0x0102 0xEB59 0x080A 0xEB41 0x0102 0xEB42 0x0143 0xEB42 0x71C3 0xEB42
// EXPECT_HALFWORDS: 0x0153 0xEB42 0x0113 0xEB42 0x0163 0xEB42 0x0123 0xEB42 0x0173 0xEB42
// EXPECT_HALFWORDS: 0x71F3 0xEB42 0x0133 0xEB52 0x1103 0xF142 0x0100 0xF142 0x01FF 0xF142
// EXPECT_HALFWORDS: 0x11AB 0xF142 0x21AB 0xF142 0x31AB 0xF142 0x4100 0xF542 0x717F 0xF542
// EXPECT_HALFWORDS: 0x7182 0xF142 0x41FF 0xF142 0x417F 0xF542 0x31FF 0xF152 0x0101 0xF149
// EXPECT_HALFWORDS: 0x0955 0xBF18 0xF142 0x0103
int main() {
#if defined(__STM32__)
    asm {
        adcs r1, r2
        adcs r3, r3, r7
        it eq
        adceq r1, r2
        adcs r4, r5, r4
        adc r1, r2, r3
        adc r12, lr, r8
        adc r1, r2
        adcs r8, r9, r10
        adc.w r1, r1, r2
        adc r1, r2, r3, lsl 1
        adc r1, r2, r3, lsl 31
        adc r1, r2, r3, lsr 1
        adc r1, r2, r3, lsr 32
        adc r1, r2, r3, asr 1
        adc r1, r2, r3, asr 32
        adc r1, r2, r3, ror 1
        adc r1, r2, r3, ror 31
        adc r1, r2, r3, rrx
        adcs r1, r2, r3, lsl 4
        adc r1, r2, 0
        adc r1, r2, 255
        adc r1, r2, 0x00ab00ab
        adc r1, r2, 0xab00ab00
        adc r1, r2, 0xabababab
        adc r1, r2, 0x80000000
        adc r1, r2, 0x3fc
        adc r1, r2, 0x104
        adc r1, r2, 0x7f800000
        adc r1, r2, 0xff000000
        adc r1, r2, 0x1fe00
        adcs r1, r2, 1
        adc r9, 0x55
        it ne
        adcne r1, r2, 3
    }
#endif
    return 0;
}
