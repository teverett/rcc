// Cortex-M3 (ARMv7-M) 'dp_sbc' group: sbc, sbcs.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4191 0x41BB 0xBF08 0x4191 0xEB62 0x0103 0xEB6E 0x0C08 0xEB61 0x0102
// EXPECT_HALFWORDS: 0xEB79 0x080A 0xEB61 0x0102 0xEB62 0x0143 0xEB62 0x71C3 0xEB62 0x0153
// EXPECT_HALFWORDS: 0xEB62 0x0113 0xEB62 0x0163 0xEB62 0x0123 0xEB62 0x0173 0xEB62 0x71F3
// EXPECT_HALFWORDS: 0xEB62 0x0133 0xEB72 0x1103 0xF162 0x0100 0xF162 0x01FF 0xF162 0x11AB
// EXPECT_HALFWORDS: 0xF162 0x21AB 0xF162 0x31AB 0xF162 0x4100 0xF562 0x717F 0xF562 0x7182
// EXPECT_HALFWORDS: 0xF162 0x41FF 0xF162 0x417F 0xF562 0x31FF 0xF172 0x0101 0xF169 0x0955
// EXPECT_HALFWORDS: 0xBF18 0xF162 0x0103
int main() {
#if defined(__STM32__)
    asm {
        sbcs r1, r2
        sbcs r3, r3, r7
        it eq
        sbceq r1, r2
        sbc r1, r2, r3
        sbc r12, lr, r8
        sbc r1, r2
        sbcs r8, r9, r10
        sbc.w r1, r1, r2
        sbc r1, r2, r3, lsl 1
        sbc r1, r2, r3, lsl 31
        sbc r1, r2, r3, lsr 1
        sbc r1, r2, r3, lsr 32
        sbc r1, r2, r3, asr 1
        sbc r1, r2, r3, asr 32
        sbc r1, r2, r3, ror 1
        sbc r1, r2, r3, ror 31
        sbc r1, r2, r3, rrx
        sbcs r1, r2, r3, lsl 4
        sbc r1, r2, 0
        sbc r1, r2, 255
        sbc r1, r2, 0x00ab00ab
        sbc r1, r2, 0xab00ab00
        sbc r1, r2, 0xabababab
        sbc r1, r2, 0x80000000
        sbc r1, r2, 0x3fc
        sbc r1, r2, 0x104
        sbc r1, r2, 0x7f800000
        sbc r1, r2, 0xff000000
        sbc r1, r2, 0x1fe00
        sbcs r1, r2, 1
        sbc r9, 0x55
        it ne
        sbcne r1, r2, 3
    }
#endif
    return 0;
}
