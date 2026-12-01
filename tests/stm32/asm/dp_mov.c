// Cortex-M3 (ARMv7-M) 'dp_mov' group: mov, movs.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x2000 0x27FF 0xBF08 0x2309 0xF04F 0x0001 0xF04F 0x08FF 0xF44F 0x3080
// EXPECT_HALFWORDS: 0xF04F 0x10FF 0xF04F 0x30FF 0xF44F 0x7080 0xF04F 0x4C00 0xF240 0x1000
// EXPECT_HALFWORDS: 0xF64F 0x7000 0xF241 0x2034 0xF64F 0x7AFF 0xF06F 0x0001 0xF46F 0x407F
// EXPECT_HALFWORDS: 0xF45F 0x7080 0xF05F 0x0801 0xF05F 0x0001 0x4608 0x46C8 0x4660 0x4685
// EXPECT_HALFWORDS: 0x466F 0x469E 0x4678 0x0008 0x0037 0xEA4F 0x0001 0xEA5F 0x0809 0xEA5F
// EXPECT_HALFWORDS: 0x0001 0xBF08 0xEA5F 0x0001 0xEA4F 0x0081 0x08C8 0xEA4F 0x0829 0xEA4F
// EXPECT_HALFWORDS: 0x1071 0xEA4F 0x0031
int main() {
#if defined(__STM32__)
    asm {
        movs r0, 0
        movs r7, 255
        it eq
        moveq r3, 9
        mov r0, 1
        mov r8, 255
        mov r0, 0x10000
        mov r0, 0x00ff00ff
        mov r0, 0xffffffff
        mov.w r0, 256
        mov r12, 0x80000000
        mov r0, 256
        mov r0, 0xff00
        mov r0, 0x1234
        mov r10, 0xffff
        mov r0, 0xfffffffe
        mov r0, 0xffff00ff
        movs r0, 256
        movs r8, 1
        movs.w r0, 1
        mov r0, r1
        mov r8, r9
        mov r0, r12
        mov sp, r0
        mov r7, sp
        mov lr, r3
        mov r0, pc
        movs r0, r1
        movs r7, r6
        mov.w r0, r1
        movs r8, r9
        movs.w r0, r1
        it eq
        movseq r0, r1
        mov r0, r1, lsl 2
        movs r0, r1, lsr 3
        mov r8, r9, asr 32
        mov r0, r1, ror 5
        mov r0, r1, rrx
    }
#endif
    return 0;
}
