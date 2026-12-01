// ARM generic coprocessor loads and stores.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xED932100 0xED932101 0xED1321FF 0xED9321FF 0xEDB32102 0xED332102
// EXPECT_WORDS: 0xECB32102 0xEC332102 0xEC932105 0xEC9321FF 0xEDD32100 0xEDD32101
// EXPECT_WORDS: 0xED5321FF 0xEDD321FF 0xEDF32102 0xED732102 0xECF32102 0xEC732102
// EXPECT_WORDS: 0xECD32105 0xECD321FF 0xED832100 0xED832101 0xED0321FF 0xED8321FF
// EXPECT_WORDS: 0xEDA32102 0xED232102 0xECA32102 0xEC232102 0xEC832105 0xEC8321FF
// EXPECT_WORDS: 0xEDC32100 0xEDC32101 0xED4321FF 0xEDC321FF 0xEDE32102 0xED632102
// EXPECT_WORDS: 0xECE32102 0xEC632102 0xECC32105 0xECC321FF 0xFD932100 0xFD932101
// EXPECT_WORDS: 0xFD1321FF 0xFD9321FF 0xFDB32102 0xFD332102 0xFCB32102 0xFC332102
// EXPECT_WORDS: 0xFC932105 0xFC9321FF 0xFDD32100 0xFDD32101 0xFD5321FF 0xFDD321FF
// EXPECT_WORDS: 0xFDF32102 0xFD732102 0xFCF32102 0xFC732102 0xFCD32105 0xFCD321FF
// EXPECT_WORDS: 0xFD832100 0xFD832101 0xFD0321FF 0xFD8321FF 0xFDA32102 0xFD232102
// EXPECT_WORDS: 0xFCA32102 0xFC232102 0xFC832105 0xFC8321FF 0xFDC32100 0xFDC32101
// EXPECT_WORDS: 0xFD4321FF 0xFDC321FF 0xFDE32102 0xFD632102 0xFCE32102 0xFC632102
// EXPECT_WORDS: 0xFCC32105 0xFCC321FF 0xED9F5E00 0xE320F000 0xEDDF5E00 0xE320F000
int main() {
#if defined(__ARMV7A__)
    asm {
        ldc p1, c2, [r3]
        ldc p1, c2, [r3+4]
        ldc p1, c2, [r3-1020]
        ldc p1, c2, [r3+1020]
        ldc p1, c2, wb [r3+8]
        ldc p1, c2, wb [r3-8]
        ldc p1, c2, [r3], 8
        ldc p1, c2, [r3], -8
        ldc p1, c2, [r3], option 5
        ldc p1, c2, [r3], option 255
        ldcl p1, c2, [r3]
        ldcl p1, c2, [r3+4]
        ldcl p1, c2, [r3-1020]
        ldcl p1, c2, [r3+1020]
        ldcl p1, c2, wb [r3+8]
        ldcl p1, c2, wb [r3-8]
        ldcl p1, c2, [r3], 8
        ldcl p1, c2, [r3], -8
        ldcl p1, c2, [r3], option 5
        ldcl p1, c2, [r3], option 255
        stc p1, c2, [r3]
        stc p1, c2, [r3+4]
        stc p1, c2, [r3-1020]
        stc p1, c2, [r3+1020]
        stc p1, c2, wb [r3+8]
        stc p1, c2, wb [r3-8]
        stc p1, c2, [r3], 8
        stc p1, c2, [r3], -8
        stc p1, c2, [r3], option 5
        stc p1, c2, [r3], option 255
        stcl p1, c2, [r3]
        stcl p1, c2, [r3+4]
        stcl p1, c2, [r3-1020]
        stcl p1, c2, [r3+1020]
        stcl p1, c2, wb [r3+8]
        stcl p1, c2, wb [r3-8]
        stcl p1, c2, [r3], 8
        stcl p1, c2, [r3], -8
        stcl p1, c2, [r3], option 5
        stcl p1, c2, [r3], option 255
        ldc2 p1, c2, [r3]
        ldc2 p1, c2, [r3+4]
        ldc2 p1, c2, [r3-1020]
        ldc2 p1, c2, [r3+1020]
        ldc2 p1, c2, wb [r3+8]
        ldc2 p1, c2, wb [r3-8]
        ldc2 p1, c2, [r3], 8
        ldc2 p1, c2, [r3], -8
        ldc2 p1, c2, [r3], option 5
        ldc2 p1, c2, [r3], option 255
        ldc2l p1, c2, [r3]
        ldc2l p1, c2, [r3+4]
        ldc2l p1, c2, [r3-1020]
        ldc2l p1, c2, [r3+1020]
        ldc2l p1, c2, wb [r3+8]
        ldc2l p1, c2, wb [r3-8]
        ldc2l p1, c2, [r3], 8
        ldc2l p1, c2, [r3], -8
        ldc2l p1, c2, [r3], option 5
        ldc2l p1, c2, [r3], option 255
        stc2 p1, c2, [r3]
        stc2 p1, c2, [r3+4]
        stc2 p1, c2, [r3-1020]
        stc2 p1, c2, [r3+1020]
        stc2 p1, c2, wb [r3+8]
        stc2 p1, c2, wb [r3-8]
        stc2 p1, c2, [r3], 8
        stc2 p1, c2, [r3], -8
        stc2 p1, c2, [r3], option 5
        stc2 p1, c2, [r3], option 255
        stc2l p1, c2, [r3]
        stc2l p1, c2, [r3+4]
        stc2l p1, c2, [r3-1020]
        stc2l p1, c2, [r3+1020]
        stc2l p1, c2, wb [r3+8]
        stc2l p1, c2, wb [r3-8]
        stc2l p1, c2, [r3], 8
        stc2l p1, c2, [r3], -8
        stc2l p1, c2, [r3], option 5
        stc2l p1, c2, [r3], option 255
        ldc p14, c5, L80
        nop
        L80:
        ldcl p14, c5, L81
        nop
        L81:
    }
#endif
    return 0;
}
