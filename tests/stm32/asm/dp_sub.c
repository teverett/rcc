// Cortex-M3 (ARMv7-M) 'dp_sub' group: sub, subs, subw.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x1AD1 0x1E11 0x1FD1 0x1F49 0x3D00 0x3DFF 0x3EC8 0xBF04 0x1AD1 0x1F11
// EXPECT_HALFWORDS: 0xBF08 0x3F64 0xEBA2 0x0103 0xEBB9 0x080A 0xEBA2 0x0143 0xEBA2 0x71C3
// EXPECT_HALFWORDS: 0xEBA2 0x0153 0xEBA2 0x0113 0xEBA2 0x0163 0xEBA2 0x0123 0xEBA2 0x0173
// EXPECT_HALFWORDS: 0xEBA2 0x71F3 0xEBA2 0x0133 0xF1A2 0x0100 0xF1A2 0x01FF 0xF1A2 0x11AB
// EXPECT_HALFWORDS: 0xF1A2 0x21AB 0xF1A2 0x31AB 0xF1A2 0x4100 0xF5A2 0x717F 0xF5A2 0x7182
// EXPECT_HALFWORDS: 0xF1A2 0x41FF 0xF1A2 0x417F 0xF5A2 0x31FF 0xF5B9 0x7880 0xF5B2 0x6180
// EXPECT_HALFWORDS: 0xF2A2 0x1101 0xF6A2 0x71FF 0xF5A2 0x717A 0xF2A2 0x0100 0xF6A2 0x71FF
// EXPECT_HALFWORDS: 0xF2AB 0x1C23 0xF102 0x0104 0xF204 0x1301 0x1C51 0xB081 0xB0FF 0xB084
// EXPECT_HALFWORDS: 0xF5AD 0x7D00 0xF1AD 0x0D04 0xF2AD 0x1101 0xF1AD 0x0804 0xF1BD 0x0108
// EXPECT_HALFWORDS: 0xEBAD 0x0102 0xEBAD 0x0D83 0xEBA2 0x0103 0xF2AF 0x0108 0xF6AF 0x71FF
int main() {
#if defined(__STM32__)
    asm {
        subs r1, r2, r3
        subs r1, r2, 0
        subs r1, r2, 7
        subs r1, r1, 5
        subs r5, 0
        subs r5, 255
        subs r6, r6, 200
        itt eq
        subeq r1, r2, r3
        subeq r1, r2, 4
        it eq
        subeq r7, 100
        sub r1, r2, r3
        subs r8, r9, r10
        sub r1, r2, r3, lsl 1
        sub r1, r2, r3, lsl 31
        sub r1, r2, r3, lsr 1
        sub r1, r2, r3, lsr 32
        sub r1, r2, r3, asr 1
        sub r1, r2, r3, asr 32
        sub r1, r2, r3, ror 1
        sub r1, r2, r3, ror 31
        sub r1, r2, r3, rrx
        sub r1, r2, 0
        sub r1, r2, 255
        sub r1, r2, 0x00ab00ab
        sub r1, r2, 0xab00ab00
        sub r1, r2, 0xabababab
        sub r1, r2, 0x80000000
        sub r1, r2, 0x3fc
        sub r1, r2, 0x104
        sub r1, r2, 0x7f800000
        sub r1, r2, 0xff000000
        sub r1, r2, 0x1fe00
        subs r8, r9, 0x100
        subs r1, r2, 0x400
        sub r1, r2, 0x101
        sub r1, r2, 4095
        sub r1, r2, 1000
        subw r1, r2, 0
        subw r1, r2, 4095
        subw r12, r11, 0x123
        sub r1, r2, -4
        sub r3, r4, -0x101
        subs r1, r2, -1
        sub sp, sp, 4
        sub sp, sp, 508
        sub sp, 16
        sub sp, sp, 512
        sub.w sp, sp, 4
        sub r1, sp, 0x101
        sub r8, sp, 4
        subs r1, sp, 8
        sub r1, sp, r2
        sub sp, sp, r3, lsl 2
        sub.w r1, r2, r3
        subw r1, pc, 8
        subw r1, pc, 4095
    }
#endif
    return 0;
}
