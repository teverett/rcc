// Cortex-M3 (ARMv7-M) 'dp_bic' group: bic, bics.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4391 0x43BB 0xBF08 0x4391 0xEA22 0x0103 0xEA2E 0x0C08 0xEA21 0x0102
// EXPECT_HALFWORDS: 0xEA39 0x080A 0xEA21 0x0102 0xEA22 0x0143 0xEA22 0x71C3 0xEA22 0x0153
// EXPECT_HALFWORDS: 0xEA22 0x0113 0xEA22 0x0163 0xEA22 0x0123 0xEA22 0x0173 0xEA22 0x71F3
// EXPECT_HALFWORDS: 0xEA22 0x0133 0xEA32 0x1103 0xF022 0x0100 0xF022 0x01FF 0xF022 0x11AB
// EXPECT_HALFWORDS: 0xF022 0x21AB 0xF022 0x31AB 0xF022 0x4100 0xF422 0x717F 0xF422 0x7182
// EXPECT_HALFWORDS: 0xF022 0x41FF 0xF022 0x417F 0xF422 0x31FF 0xF032 0x0101 0xF029 0x0955
// EXPECT_HALFWORDS: 0xBF18 0xF022 0x0103
int main() {
#if defined(__STM32__)
    asm {
        bics r1, r2
        bics r3, r3, r7
        it eq
        biceq r1, r2
        bic r1, r2, r3
        bic r12, lr, r8
        bic r1, r2
        bics r8, r9, r10
        bic.w r1, r1, r2
        bic r1, r2, r3, lsl 1
        bic r1, r2, r3, lsl 31
        bic r1, r2, r3, lsr 1
        bic r1, r2, r3, lsr 32
        bic r1, r2, r3, asr 1
        bic r1, r2, r3, asr 32
        bic r1, r2, r3, ror 1
        bic r1, r2, r3, ror 31
        bic r1, r2, r3, rrx
        bics r1, r2, r3, lsl 4
        bic r1, r2, 0
        bic r1, r2, 255
        bic r1, r2, 0x00ab00ab
        bic r1, r2, 0xab00ab00
        bic r1, r2, 0xabababab
        bic r1, r2, 0x80000000
        bic r1, r2, 0x3fc
        bic r1, r2, 0x104
        bic r1, r2, 0x7f800000
        bic r1, r2, 0xff000000
        bic r1, r2, 0x1fe00
        bics r1, r2, 1
        bic r9, 0x55
        it ne
        bicne r1, r2, 3
    }
#endif
    return 0;
}
