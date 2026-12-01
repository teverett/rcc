// Cortex-M3 (ARMv7-M) 'dp_and' group: and, ands.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4011 0x403B 0xBF08 0x4011 0x402C 0xEA02 0x0103 0xEA0E 0x0C08 0xEA01
// EXPECT_HALFWORDS: 0x0102 0xEA19 0x080A 0xEA01 0x0102 0xEA02 0x0143 0xEA02 0x71C3 0xEA02
// EXPECT_HALFWORDS: 0x0153 0xEA02 0x0113 0xEA02 0x0163 0xEA02 0x0123 0xEA02 0x0173 0xEA02
// EXPECT_HALFWORDS: 0x71F3 0xEA02 0x0133 0xEA12 0x1103 0xF002 0x0100 0xF002 0x01FF 0xF002
// EXPECT_HALFWORDS: 0x11AB 0xF002 0x21AB 0xF002 0x31AB 0xF002 0x4100 0xF402 0x717F 0xF402
// EXPECT_HALFWORDS: 0x7182 0xF002 0x41FF 0xF002 0x417F 0xF402 0x31FF 0xF012 0x0101 0xF009
// EXPECT_HALFWORDS: 0x0955 0xBF18 0xF002 0x0103
int main() {
#if defined(__STM32__)
    asm {
        ands r1, r2
        ands r3, r3, r7
        it eq
        andeq r1, r2
        ands r4, r5, r4
        and r1, r2, r3
        and r12, lr, r8
        and r1, r2
        ands r8, r9, r10
        and.w r1, r1, r2
        and r1, r2, r3, lsl 1
        and r1, r2, r3, lsl 31
        and r1, r2, r3, lsr 1
        and r1, r2, r3, lsr 32
        and r1, r2, r3, asr 1
        and r1, r2, r3, asr 32
        and r1, r2, r3, ror 1
        and r1, r2, r3, ror 31
        and r1, r2, r3, rrx
        ands r1, r2, r3, lsl 4
        and r1, r2, 0
        and r1, r2, 255
        and r1, r2, 0x00ab00ab
        and r1, r2, 0xab00ab00
        and r1, r2, 0xabababab
        and r1, r2, 0x80000000
        and r1, r2, 0x3fc
        and r1, r2, 0x104
        and r1, r2, 0x7f800000
        and r1, r2, 0xff000000
        and r1, r2, 0x1fe00
        ands r1, r2, 1
        and r9, 0x55
        it ne
        andne r1, r2, 3
    }
#endif
    return 0;
}
