// Cortex-M3 (ARMv7-M) 'dp_test' group: cmn, cmp, teq, tst.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x4208 0x4237 0xBF08 0x421A 0xEA10 0x0F01 0xEA18 0x0F09 0xEA10 0x0FC1
// EXPECT_HALFWORDS: 0xEA1C 0x1FFE 0xEA11 0x0F32 0xF011 0x0F00 0xF011 0x0FFF 0xF411 0x7F80
// EXPECT_HALFWORDS: 0xF011 0x2FAB 0xF011 0x3FFF 0xF019 0x0F01 0xEA90 0x0F01 0xEA98 0x0F09
// EXPECT_HALFWORDS: 0xEA90 0x0FC1 0xEA9C 0x1FFE 0xEA91 0x0F32 0xF091 0x0F00 0xF091 0x0FFF
// EXPECT_HALFWORDS: 0xF491 0x7F80 0xF091 0x2FAB 0xF091 0x3FFF 0xF099 0x0F01 0x4288 0x42B7
// EXPECT_HALFWORDS: 0xBF08 0x429A 0xEBB0 0x0F01 0x45C8 0xEBB0 0x0FC1 0xEBBC 0x1FFE 0xEBB1
// EXPECT_HALFWORDS: 0x0F32 0x2900 0x29FF 0xF5B1 0x7F80 0xF1B1 0x2FAB 0xF1B1 0x3FFF 0xF1B9
// EXPECT_HALFWORDS: 0x0F01 0x42C8 0x42F7 0xBF08 0x42DA 0xEB10 0x0F01 0xEB18 0x0F09 0xEB10
// EXPECT_HALFWORDS: 0x0FC1 0xEB1C 0x1FFE 0xEB11 0x0F32 0xF111 0x0F00 0xF111 0x0FFF 0xF511
// EXPECT_HALFWORDS: 0x7F80 0xF111 0x2FAB 0xF111 0x3FFF 0xF119 0x0F01 0x2800 0x2FFF 0x4580
// EXPECT_HALFWORDS: 0x4540 0x4585 0x45D1 0x45E6 0xF1B1 0x3FFF 0xF511 0x7F80 0xF1B1 0x0F02
// EXPECT_HALFWORDS: 0xF5B1 0x7F80 0xF1BD 0x0F04
int main() {
#if defined(__STM32__)
    asm {
        tst r0, r1
        tst r7, r6
        it eq
        tsteq r2, r3
        tst.w r0, r1
        tst r8, r9
        tst r0, r1, lsl 3
        tst r12, lr, ror 7
        tst r1, r2, rrx
        tst r1, 0
        tst r1, 255
        tst r1, 0x100
        tst r1, 0xab00ab00
        tst r1, 0xffffffff
        tst r9, 1
        teq.w r0, r1
        teq r8, r9
        teq r0, r1, lsl 3
        teq r12, lr, ror 7
        teq r1, r2, rrx
        teq r1, 0
        teq r1, 255
        teq r1, 0x100
        teq r1, 0xab00ab00
        teq r1, 0xffffffff
        teq r9, 1
        cmp r0, r1
        cmp r7, r6
        it eq
        cmpeq r2, r3
        cmp.w r0, r1
        cmp r8, r9
        cmp r0, r1, lsl 3
        cmp r12, lr, ror 7
        cmp r1, r2, rrx
        cmp r1, 0
        cmp r1, 255
        cmp r1, 0x100
        cmp r1, 0xab00ab00
        cmp r1, 0xffffffff
        cmp r9, 1
        cmn r0, r1
        cmn r7, r6
        it eq
        cmneq r2, r3
        cmn.w r0, r1
        cmn r8, r9
        cmn r0, r1, lsl 3
        cmn r12, lr, ror 7
        cmn r1, r2, rrx
        cmn r1, 0
        cmn r1, 255
        cmn r1, 0x100
        cmn r1, 0xab00ab00
        cmn r1, 0xffffffff
        cmn r9, 1
        cmp r0, 0
        cmp r7, 255
        cmp r8, r0
        cmp r0, r8
        cmp sp, r0
        cmp r9, r10
        cmp lr, r12
        cmp r1, -1
        cmp r1, -256
        cmn r1, -2
        cmn r1, -0x100
        cmp sp, 4
    }
#endif
    return 0;
}
