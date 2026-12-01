// Cortex-M3 (ARMv7-M) 'coprocessor_ldst' group: ldc, ldc2, ldc2l, ldcl, stc, stc2, stc2l, stcl.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xED93 0x2100 0xED93 0x21FF 0xED13 0x21FF 0xEDB3 0x2102 0xEC33 0x2102
// EXPECT_HALFWORDS: 0xECB3 0x21FF 0xEC93 0x2105 0xEC93 0x21FF 0xED83 0x2100 0xED83 0x21FF
// EXPECT_HALFWORDS: 0xED03 0x21FF 0xEDA3 0x2102 0xEC23 0x2102 0xECA3 0x21FF 0xEC83 0x2105
// EXPECT_HALFWORDS: 0xEC83 0x21FF 0xEDD3 0x2100 0xEDD3 0x21FF 0xED53 0x21FF 0xEDF3 0x2102
// EXPECT_HALFWORDS: 0xEC73 0x2102 0xECF3 0x21FF 0xECD3 0x2105 0xECD3 0x21FF 0xEDC3 0x2100
// EXPECT_HALFWORDS: 0xEDC3 0x21FF 0xED43 0x21FF 0xEDE3 0x2102 0xEC63 0x2102 0xECE3 0x21FF
// EXPECT_HALFWORDS: 0xECC3 0x2105 0xECC3 0x21FF 0xFD93 0x2100 0xFD93 0x21FF 0xFD13 0x21FF
// EXPECT_HALFWORDS: 0xFDB3 0x2102 0xFC33 0x2102 0xFCB3 0x21FF 0xFC93 0x2105 0xFC93 0x21FF
// EXPECT_HALFWORDS: 0xFD83 0x2100 0xFD83 0x21FF 0xFD03 0x21FF 0xFDA3 0x2102 0xFC23 0x2102
// EXPECT_HALFWORDS: 0xFCA3 0x21FF 0xFC83 0x2105 0xFC83 0x21FF 0xFDD3 0x2100 0xFDD3 0x21FF
// EXPECT_HALFWORDS: 0xFD53 0x21FF 0xFDF3 0x2102 0xFC73 0x2102 0xFCF3 0x21FF 0xFCD3 0x2105
// EXPECT_HALFWORDS: 0xFCD3 0x21FF 0xFDC3 0x2100 0xFDC3 0x21FF 0xFD43 0x21FF 0xFDE3 0x2102
// EXPECT_HALFWORDS: 0xFC63 0x2102 0xFCE3 0x21FF 0xFCC3 0x2105 0xFCC3 0x21FF
int main() {
#if defined(__STM32__)
    asm {
        ldc p1, c2, [r3]
        ldc p1, c2, [r3+1020]
        ldc p1, c2, [r3-1020]
        ldc p1, c2, wb [r3+8]
        ldc p1, c2, [r3], -8
        ldc p1, c2, [r3], 1020
        ldc p1, c2, [r3], option 5
        ldc p1, c2, [r3], option 255
        stc p1, c2, [r3]
        stc p1, c2, [r3+1020]
        stc p1, c2, [r3-1020]
        stc p1, c2, wb [r3+8]
        stc p1, c2, [r3], -8
        stc p1, c2, [r3], 1020
        stc p1, c2, [r3], option 5
        stc p1, c2, [r3], option 255
        ldcl p1, c2, [r3]
        ldcl p1, c2, [r3+1020]
        ldcl p1, c2, [r3-1020]
        ldcl p1, c2, wb [r3+8]
        ldcl p1, c2, [r3], -8
        ldcl p1, c2, [r3], 1020
        ldcl p1, c2, [r3], option 5
        ldcl p1, c2, [r3], option 255
        stcl p1, c2, [r3]
        stcl p1, c2, [r3+1020]
        stcl p1, c2, [r3-1020]
        stcl p1, c2, wb [r3+8]
        stcl p1, c2, [r3], -8
        stcl p1, c2, [r3], 1020
        stcl p1, c2, [r3], option 5
        stcl p1, c2, [r3], option 255
        ldc2 p1, c2, [r3]
        ldc2 p1, c2, [r3+1020]
        ldc2 p1, c2, [r3-1020]
        ldc2 p1, c2, wb [r3+8]
        ldc2 p1, c2, [r3], -8
        ldc2 p1, c2, [r3], 1020
        ldc2 p1, c2, [r3], option 5
        ldc2 p1, c2, [r3], option 255
        stc2 p1, c2, [r3]
        stc2 p1, c2, [r3+1020]
        stc2 p1, c2, [r3-1020]
        stc2 p1, c2, wb [r3+8]
        stc2 p1, c2, [r3], -8
        stc2 p1, c2, [r3], 1020
        stc2 p1, c2, [r3], option 5
        stc2 p1, c2, [r3], option 255
        ldc2l p1, c2, [r3]
        ldc2l p1, c2, [r3+1020]
        ldc2l p1, c2, [r3-1020]
        ldc2l p1, c2, wb [r3+8]
        ldc2l p1, c2, [r3], -8
        ldc2l p1, c2, [r3], 1020
        ldc2l p1, c2, [r3], option 5
        ldc2l p1, c2, [r3], option 255
        stc2l p1, c2, [r3]
        stc2l p1, c2, [r3+1020]
        stc2l p1, c2, [r3-1020]
        stc2l p1, c2, wb [r3+8]
        stc2l p1, c2, [r3], -8
        stc2l p1, c2, [r3], 1020
        stc2l p1, c2, [r3], option 5
        stc2l p1, c2, [r3], option 255
    }
#endif
    return 0;
}
