// Cortex-M3 (ARMv7-M) 'dp_eor' group: eor, eors.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4051 0x407B 0xBF08 0x4051 0x406C 0xEA82 0x0103 0xEA8E 0x0C08 0xEA81
// EXPECT_HALFWORDS: 0x0102 0xEA99 0x080A 0xEA81 0x0102 0xEA82 0x0143 0xEA82 0x71C3 0xEA82
// EXPECT_HALFWORDS: 0x0153 0xEA82 0x0113 0xEA82 0x0163 0xEA82 0x0123 0xEA82 0x0173 0xEA82
// EXPECT_HALFWORDS: 0x71F3 0xEA82 0x0133 0xEA92 0x1103 0xF082 0x0100 0xF082 0x01FF 0xF082
// EXPECT_HALFWORDS: 0x11AB 0xF082 0x21AB 0xF082 0x31AB 0xF082 0x4100 0xF482 0x717F 0xF482
// EXPECT_HALFWORDS: 0x7182 0xF082 0x41FF 0xF082 0x417F 0xF482 0x31FF 0xF092 0x0101 0xF089
// EXPECT_HALFWORDS: 0x0955 0xBF18 0xF082 0x0103
int main() {
#if defined(__STM32__)
    asm {
        eors r1, r2
        eors r3, r3, r7
        it eq
        eoreq r1, r2
        eors r4, r5, r4
        eor r1, r2, r3
        eor r12, lr, r8
        eor r1, r2
        eors r8, r9, r10
        eor.w r1, r1, r2
        eor r1, r2, r3, lsl 1
        eor r1, r2, r3, lsl 31
        eor r1, r2, r3, lsr 1
        eor r1, r2, r3, lsr 32
        eor r1, r2, r3, asr 1
        eor r1, r2, r3, asr 32
        eor r1, r2, r3, ror 1
        eor r1, r2, r3, ror 31
        eor r1, r2, r3, rrx
        eors r1, r2, r3, lsl 4
        eor r1, r2, 0
        eor r1, r2, 255
        eor r1, r2, 0x00ab00ab
        eor r1, r2, 0xab00ab00
        eor r1, r2, 0xabababab
        eor r1, r2, 0x80000000
        eor r1, r2, 0x3fc
        eor r1, r2, 0x104
        eor r1, r2, 0x7f800000
        eor r1, r2, 0xff000000
        eor r1, r2, 0x1fe00
        eors r1, r2, 1
        eor r9, 0x55
        it ne
        eorne r1, r2, 3
    }
#endif
    return 0;
}
