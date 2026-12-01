// Cortex-M3 (ARMv7-M) 'dp_add' group: add, adds, addw.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x18D1 0x1C11 0x1DD1 0x1D49 0x3500 0x35FF 0x36C8 0xBF04 0x18D1 0x1D11
// EXPECT_HALFWORDS: 0xBF08 0x3764 0xEB02 0x0103 0xEB19 0x080A 0xEB02 0x0143 0xEB02 0x71C3
// EXPECT_HALFWORDS: 0xEB02 0x0153 0xEB02 0x0113 0xEB02 0x0163 0xEB02 0x0123 0xEB02 0x0173
// EXPECT_HALFWORDS: 0xEB02 0x71F3 0xEB02 0x0133 0xF102 0x0100 0xF102 0x01FF 0xF102 0x11AB
// EXPECT_HALFWORDS: 0xF102 0x21AB 0xF102 0x31AB 0xF102 0x4100 0xF502 0x717F 0xF502 0x7182
// EXPECT_HALFWORDS: 0xF102 0x41FF 0xF102 0x417F 0xF502 0x31FF 0xF519 0x7880 0xF512 0x6180
// EXPECT_HALFWORDS: 0xF202 0x1101 0xF602 0x71FF 0xF502 0x717A 0xF202 0x0100 0xF602 0x71FF
// EXPECT_HALFWORDS: 0xF20B 0x1C23 0xF1A2 0x0104 0xF2A4 0x1301 0x1E51 0xB001 0xB07F 0xB004
// EXPECT_HALFWORDS: 0xF50D 0x7D00 0xF10D 0x0D04 0xF20D 0x1101 0xF10D 0x0804 0xF11D 0x0108
// EXPECT_HALFWORDS: 0xEB0D 0x0102 0xEB0D 0x0D83 0xEB02 0x0103 0x44C8 0x4440 0x4488 0x44E6
// EXPECT_HALFWORDS: 0x4411 0x4411 0x4411 0xBF04 0x4411 0x4488 0xA900 0xA9FF 0x4469 0x4495
// EXPECT_HALFWORDS: 0xF101 0x0101 0xF108 0x08FF 0xF20F 0x0108 0xF20F 0x1101 0xF60F 0x71FF
int main() {
#if defined(__STM32__)
    asm {
        adds r1, r2, r3
        adds r1, r2, 0
        adds r1, r2, 7
        adds r1, r1, 5
        adds r5, 0
        adds r5, 255
        adds r6, r6, 200
        itt eq
        addeq r1, r2, r3
        addeq r1, r2, 4
        it eq
        addeq r7, 100
        add r1, r2, r3
        adds r8, r9, r10
        add r1, r2, r3, lsl 1
        add r1, r2, r3, lsl 31
        add r1, r2, r3, lsr 1
        add r1, r2, r3, lsr 32
        add r1, r2, r3, asr 1
        add r1, r2, r3, asr 32
        add r1, r2, r3, ror 1
        add r1, r2, r3, ror 31
        add r1, r2, r3, rrx
        add r1, r2, 0
        add r1, r2, 255
        add r1, r2, 0x00ab00ab
        add r1, r2, 0xab00ab00
        add r1, r2, 0xabababab
        add r1, r2, 0x80000000
        add r1, r2, 0x3fc
        add r1, r2, 0x104
        add r1, r2, 0x7f800000
        add r1, r2, 0xff000000
        add r1, r2, 0x1fe00
        adds r8, r9, 0x100
        adds r1, r2, 0x400
        add r1, r2, 0x101
        add r1, r2, 4095
        add r1, r2, 1000
        addw r1, r2, 0
        addw r1, r2, 4095
        addw r12, r11, 0x123
        add r1, r2, -4
        add r3, r4, -0x101
        adds r1, r2, -1
        add sp, sp, 4
        add sp, sp, 508
        add sp, 16
        add sp, sp, 512
        add.w sp, sp, 4
        add r1, sp, 0x101
        add r8, sp, 4
        adds r1, sp, 8
        add r1, sp, r2
        add sp, sp, r3, lsl 2
        add.w r1, r2, r3
        add r8, r9
        add r0, r8
        add r8, r8, r1
        add lr, r12
        add r1, r2
        add r1, r1, r2
        add r1, r2, r1
        itt eq
        addeq r1, r2
        addeq r8, r8, r1
        add r1, sp, 0
        add r1, sp, 1020
        add r1, sp, r1
        add sp, r2
        add r1, 1
        add r8, 255
        add r1, pc, 8
        add r1, pc, 0x101
        addw r1, pc, 4095
    }
#endif
    return 0;
}
