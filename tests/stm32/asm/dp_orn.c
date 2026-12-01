// Cortex-M3 (ARMv7-M) 'dp_orn' group: orn, orns.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xEA62 0x0103 0xEA6E 0x0C08 0xEA61 0x0102 0xEA79 0x080A 0xEA61 0x0102
// EXPECT_HALFWORDS: 0xEA62 0x0143 0xEA62 0x71C3 0xEA62 0x0153 0xEA62 0x0113 0xEA62 0x0163
// EXPECT_HALFWORDS: 0xEA62 0x0123 0xEA62 0x0173 0xEA62 0x71F3 0xEA62 0x0133 0xEA72 0x1103
// EXPECT_HALFWORDS: 0xF062 0x0100 0xF062 0x01FF 0xF062 0x11AB 0xF062 0x21AB 0xF062 0x31AB
// EXPECT_HALFWORDS: 0xF062 0x4100 0xF462 0x717F 0xF462 0x7182 0xF062 0x41FF 0xF062 0x417F
// EXPECT_HALFWORDS: 0xF462 0x31FF 0xF072 0x0101 0xF069 0x0955 0xBF18 0xF062 0x0103
int main() {
#if defined(__STM32__)
    asm {
        orn r1, r2, r3
        orn r12, lr, r8
        orn r1, r2
        orns r8, r9, r10
        orn.w r1, r1, r2
        orn r1, r2, r3, lsl 1
        orn r1, r2, r3, lsl 31
        orn r1, r2, r3, lsr 1
        orn r1, r2, r3, lsr 32
        orn r1, r2, r3, asr 1
        orn r1, r2, r3, asr 32
        orn r1, r2, r3, ror 1
        orn r1, r2, r3, ror 31
        orn r1, r2, r3, rrx
        orns r1, r2, r3, lsl 4
        orn r1, r2, 0
        orn r1, r2, 255
        orn r1, r2, 0x00ab00ab
        orn r1, r2, 0xab00ab00
        orn r1, r2, 0xabababab
        orn r1, r2, 0x80000000
        orn r1, r2, 0x3fc
        orn r1, r2, 0x104
        orn r1, r2, 0x7f800000
        orn r1, r2, 0xff000000
        orn r1, r2, 0x1fe00
        orns r1, r2, 1
        orn r9, 0x55
        it ne
        ornne r1, r2, 3
    }
#endif
    return 0;
}
