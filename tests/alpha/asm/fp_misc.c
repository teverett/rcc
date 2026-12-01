// Alpha opcode 0x17 copy-sign, conditional move, cvtlq/cvtql, FPCR access.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x5C220403 0x5C220423 0x5C220443 0x5C220543 0x5C220563 0x5C220583
// EXPECT_WORDS: 0x5C2205A3 0x5C2205C3 0x5C2205E3 0x5FE20203 0x5FE20603 0x5FE22603
// EXPECT_WORDS: 0x5FE2A603 0x5C210481 0x5C210481 0x5C2104A1 0x5C2104A1
int main() {
#if defined(__alpha__)
    asm {
        cpys f1,f2,f3
        cpysn f1,f2,f3
        cpyse f1,f2,f3
        fcmoveq f1,f2,f3
        fcmovne f1,f2,f3
        fcmovlt f1,f2,f3
        fcmovge f1,f2,f3
        fcmovle f1,f2,f3
        fcmovgt f1,f2,f3
        cvtlq f2,f3
        cvtql f2,f3
        cvtql/v f2,f3
        cvtql/sv f2,f3
        mt_fpcr f1
        mt_fpcr f1,f1,f1
        mf_fpcr f1
        mf_fpcr f1,f1,f1
    }
#endif
    return 0;
}
