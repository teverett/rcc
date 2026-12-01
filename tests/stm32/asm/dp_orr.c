// Cortex-M3 (ARMv7-M) 'dp_orr' group: orr, orrs.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4311 0x433B 0xBF08 0x4311 0x432C 0xEA42 0x0103 0xEA4E 0x0C08 0xEA41
// EXPECT_HALFWORDS: 0x0102 0xEA59 0x080A 0xEA41 0x0102 0xEA42 0x0143 0xEA42 0x71C3 0xEA42
// EXPECT_HALFWORDS: 0x0153 0xEA42 0x0113 0xEA42 0x0163 0xEA42 0x0123 0xEA42 0x0173 0xEA42
// EXPECT_HALFWORDS: 0x71F3 0xEA42 0x0133 0xEA52 0x1103 0xF042 0x0100 0xF042 0x01FF 0xF042
// EXPECT_HALFWORDS: 0x11AB 0xF042 0x21AB 0xF042 0x31AB 0xF042 0x4100 0xF442 0x717F 0xF442
// EXPECT_HALFWORDS: 0x7182 0xF042 0x41FF 0xF042 0x417F 0xF442 0x31FF 0xF052 0x0101 0xF049
// EXPECT_HALFWORDS: 0x0955 0xBF18 0xF042 0x0103
int main() {
#if defined(__STM32__)
    asm {
        orrs r1, r2
        orrs r3, r3, r7
        it eq
        orreq r1, r2
        orrs r4, r5, r4
        orr r1, r2, r3
        orr r12, lr, r8
        orr r1, r2
        orrs r8, r9, r10
        orr.w r1, r1, r2
        orr r1, r2, r3, lsl 1
        orr r1, r2, r3, lsl 31
        orr r1, r2, r3, lsr 1
        orr r1, r2, r3, lsr 32
        orr r1, r2, r3, asr 1
        orr r1, r2, r3, asr 32
        orr r1, r2, r3, ror 1
        orr r1, r2, r3, ror 31
        orr r1, r2, r3, rrx
        orrs r1, r2, r3, lsl 4
        orr r1, r2, 0
        orr r1, r2, 255
        orr r1, r2, 0x00ab00ab
        orr r1, r2, 0xab00ab00
        orr r1, r2, 0xabababab
        orr r1, r2, 0x80000000
        orr r1, r2, 0x3fc
        orr r1, r2, 0x104
        orr r1, r2, 0x7f800000
        orr r1, r2, 0xff000000
        orr r1, r2, 0x1fe00
        orrs r1, r2, 1
        orr r9, 0x55
        it ne
        orrne r1, r2, 3
    }
#endif
    return 0;
}
