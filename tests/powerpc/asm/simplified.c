// The remaining appendix F simplified mnemonics.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x38608000 0x3BE07FFF 0x3C60FFFF 0x3FE0FFFF 0x38640008 0x3BE1FFFC 0x7C832378 0x7C8320F8
// EXPECT_WORDS: 0x7C832379 0x7C8320F9 0x7C652050 0x7C652051 0x7C652450 0x7C652451 0x7C652010 0x7C652011
// EXPECT_WORDS: 0x7C652410 0x7C652411 0x3864FFFB 0x38647FFF 0x3C64FFFF 0x3464FFF9 0x30648000 0x5483003E
// EXPECT_WORDS: 0x5483003F 0x5483F800 0x5483F801 0x5483003E 0x5483003F 0x5483C23E 0x5483C23F 0x5483283E
// EXPECT_WORDS: 0x5483283F 0x5483D83E 0x5483D83F 0x5483043E 0x5483043F 0x5483003A 0x5483003B 0x5483200E
// EXPECT_WORDS: 0x5483200F 0x5483663E 0x5483663F 0x5083E116 0x5083E117 0x5083A116 0x5083A117 0x54832136
// EXPECT_WORDS: 0x54832137 0x548307FE 0x5483003E 0x5C83283E 0x5C83283F
int main() {
#if defined(__POWERPC__)
    asm {
        li r3,-32768
        li r31,32767
        lis r3,-1
        lis r31,65535
        la r3,8(r4)
        la r31,-4(r1)
        mr r3,r4
        not r3,r4
        mr. r3,r4
        not. r3,r4
        sub r3,r4,r5
        sub. r3,r4,r5
        subo r3,r4,r5
        subo. r3,r4,r5
        subc r3,r4,r5
        subc. r3,r4,r5
        subco r3,r4,r5
        subco. r3,r4,r5
        subi r3,r4,5
        subi r3,r4,-32767
        subis r3,r4,1
        subic. r3,r4,7
        subic r3,r4,32768
        slwi r3,r4,0
        slwi. r3,r4,0
        slwi r3,r4,31
        slwi. r3,r4,31
        srwi r3,r4,0
        srwi. r3,r4,0
        srwi r3,r4,8
        srwi. r3,r4,8
        rotlwi r3,r4,5
        rotlwi. r3,r4,5
        rotrwi r3,r4,5
        rotrwi. r3,r4,5
        clrlwi r3,r4,16
        clrlwi. r3,r4,16
        clrrwi r3,r4,2
        clrrwi. r3,r4,2
        extlwi r3,r4,8,4
        extlwi. r3,r4,8,4
        extrwi r3,r4,8,4
        extrwi. r3,r4,8,4
        inslwi r3,r4,8,4
        inslwi. r3,r4,8,4
        insrwi r3,r4,8,4
        insrwi. r3,r4,8,4
        clrlslwi r3,r4,8,4
        clrlslwi. r3,r4,8,4
        extrwi r3,r4,1,31
        extlwi r3,r4,32,0
        rotlw r3,r4,r5
        rotlw. r3,r4,r5
    }
#endif
    return 0;
}
