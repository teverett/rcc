// Cortex-M3 (ARMv7-M) 'shift' group: asr, asrs, lsl, lsls, lsr, lsrs, ror, rors, rrx.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x0048 0x07F7 0xBF08 0x00C8 0x0112 0xEA4F 0x0041 0xEA4F 0x78C9 0xEA4F
// EXPECT_HALFWORDS: 0x0081 0xEA5F 0x18C1 0x4088 0x409A 0xBFC8 0x40AC 0xFA01 0xF002 0xFA19
// EXPECT_HALFWORDS: 0xF80A 0xFA01 0xF102 0xFA00 0xF001 0x0848 0x0837 0xBF08 0x08C8 0x0912
// EXPECT_HALFWORDS: 0xEA4F 0x0051 0xEA4F 0x0819 0xEA4F 0x0091 0xEA5F 0x18D1 0x40C8 0x40DA
// EXPECT_HALFWORDS: 0xBFC8 0x40EC 0xFA21 0xF002 0xFA39 0xF80A 0xFA21 0xF102 0xFA20 0xF001
// EXPECT_HALFWORDS: 0x1048 0x1037 0xBF08 0x10C8 0x1112 0xEA4F 0x0061 0xEA4F 0x0829 0xEA4F
// EXPECT_HALFWORDS: 0x00A1 0xEA5F 0x18E1 0x4108 0x411A 0xBFC8 0x412C 0xFA41 0xF002 0xFA59
// EXPECT_HALFWORDS: 0xF80A 0xFA41 0xF102 0xFA40 0xF001 0xEA4F 0x0071 0xEA4F 0x78F9 0xEA4F
// EXPECT_HALFWORDS: 0x00B1 0xEA5F 0x18F1 0x41C8 0x41DA 0xBFC8 0x41EC 0xFA61 0xF002 0xFA79
// EXPECT_HALFWORDS: 0xF80A 0xFA61 0xF102 0xFA60 0xF001 0x0008 0xEA4F 0x0001 0xEA4F 0x0031
// EXPECT_HALFWORDS: 0xEA5F 0x0839 0xEA4F 0x0232
int main() {
#if defined(__STM32__)
    asm {
        lsls r0, r1, 1
        lsls r7, r6, 31
        it eq
        lsleq r0, r1, 3
        lsls r2, 4
        lsl r0, r1, 1
        lsl r8, r9, 31
        lsl.w r0, r1, 2
        lsls r8, r1, 7
        lsls r0, r1
        lsls r2, r2, r3
        it gt
        lslgt r4, r5
        lsl r0, r1, r2
        lsls r8, r9, r10
        lsl.w r1, r1, r2
        lsl r0, r0, r1
        lsrs r0, r1, 1
        lsrs r7, r6, 32
        it eq
        lsreq r0, r1, 3
        lsrs r2, 4
        lsr r0, r1, 1
        lsr r8, r9, 32
        lsr.w r0, r1, 2
        lsrs r8, r1, 7
        lsrs r0, r1
        lsrs r2, r2, r3
        it gt
        lsrgt r4, r5
        lsr r0, r1, r2
        lsrs r8, r9, r10
        lsr.w r1, r1, r2
        lsr r0, r0, r1
        asrs r0, r1, 1
        asrs r7, r6, 32
        it eq
        asreq r0, r1, 3
        asrs r2, 4
        asr r0, r1, 1
        asr r8, r9, 32
        asr.w r0, r1, 2
        asrs r8, r1, 7
        asrs r0, r1
        asrs r2, r2, r3
        it gt
        asrgt r4, r5
        asr r0, r1, r2
        asrs r8, r9, r10
        asr.w r1, r1, r2
        asr r0, r0, r1
        ror r0, r1, 1
        ror r8, r9, 31
        ror.w r0, r1, 2
        rors r8, r1, 7
        rors r0, r1
        rors r2, r2, r3
        it gt
        rorgt r4, r5
        ror r0, r1, r2
        rors r8, r9, r10
        ror.w r1, r1, r2
        ror r0, r0, r1
        lsls r0, r1, 0
        lsl r0, r1, 0
        rrx r0, r1
        rrxs r8, r9
        rrx r2, r2
    }
#endif
    return 0;
}
