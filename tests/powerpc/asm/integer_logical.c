// Logical, shift and rotate instructions, with their record forms.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x70830000 0x701FFFFF 0x70C51234 0x74830000 0x741FFFFF 0x74C51234 0x60830000 0x601FFFFF
// EXPECT_WORDS: 0x60C51234 0x64830000 0x641FFFFF 0x64C51234 0x68830000 0x681FFFFF 0x68C51234 0x6C830000
// EXPECT_WORDS: 0x6C1FFFFF 0x6CC51234 0x7C832838 0x7C832839 0x7C1F8838 0x7C832878 0x7C832879 0x7C1F8878
// EXPECT_WORDS: 0x7C832A38 0x7C832A39 0x7C1F8A38 0x7C832BB8 0x7C832BB9 0x7C1F8BB8 0x7C8328F8 0x7C8328F9
// EXPECT_WORDS: 0x7C1F88F8 0x7C832B78 0x7C832B79 0x7C1F8B78 0x7C832B38 0x7C832B39 0x7C1F8B38 0x7C832A78
// EXPECT_WORDS: 0x7C832A79 0x7C1F8A78 0x7C832830 0x7C832831 0x7C1F8830 0x7C832E30 0x7C832E31 0x7C1F8E30
// EXPECT_WORDS: 0x7C832C30 0x7C832C31 0x7C1F8C30 0x7C830034 0x7C830035 0x7C1F0034 0x7C830774 0x7C830775
// EXPECT_WORDS: 0x7C1F0774 0x7C830734 0x7C830735 0x7C1F0734 0x7C830670 0x7C1FFE70 0x7C830671 0x7C1FFE71
// EXPECT_WORDS: 0x5483298E 0x5483298F 0x541FF83E 0x5083298E 0x5083298F 0x501FF83E 0x5C83298E 0x5C83298F
// EXPECT_WORDS: 0x5C1F8FC0
int main() {
#if defined(__POWERPC__)
    asm {
        andi. r3,r4,0
        andi. r31,r0,65535
        andi. r5,r6,4660
        andis. r3,r4,0
        andis. r31,r0,65535
        andis. r5,r6,4660
        ori r3,r4,0
        ori r31,r0,65535
        ori r5,r6,4660
        oris r3,r4,0
        oris r31,r0,65535
        oris r5,r6,4660
        xori r3,r4,0
        xori r31,r0,65535
        xori r5,r6,4660
        xoris r3,r4,0
        xoris r31,r0,65535
        xoris r5,r6,4660
        and r3,r4,r5
        and. r3,r4,r5
        and r31,r0,r17
        andc r3,r4,r5
        andc. r3,r4,r5
        andc r31,r0,r17
        eqv r3,r4,r5
        eqv. r3,r4,r5
        eqv r31,r0,r17
        nand r3,r4,r5
        nand. r3,r4,r5
        nand r31,r0,r17
        nor r3,r4,r5
        nor. r3,r4,r5
        nor r31,r0,r17
        or r3,r4,r5
        or. r3,r4,r5
        or r31,r0,r17
        orc r3,r4,r5
        orc. r3,r4,r5
        orc r31,r0,r17
        xor r3,r4,r5
        xor. r3,r4,r5
        xor r31,r0,r17
        slw r3,r4,r5
        slw. r3,r4,r5
        slw r31,r0,r17
        sraw r3,r4,r5
        sraw. r3,r4,r5
        sraw r31,r0,r17
        srw r3,r4,r5
        srw. r3,r4,r5
        srw r31,r0,r17
        cntlzw r3,r4
        cntlzw. r3,r4
        cntlzw r31,r0
        extsb r3,r4
        extsb. r3,r4
        extsb r31,r0
        extsh r3,r4
        extsh. r3,r4
        extsh r31,r0
        srawi r3,r4,0
        srawi r31,r0,31
        srawi. r3,r4,0
        srawi. r31,r0,31
        rlwinm r3,r4,5,6,7
        rlwinm. r3,r4,5,6,7
        rlwinm r31,r0,31,0,31
        rlwimi r3,r4,5,6,7
        rlwimi. r3,r4,5,6,7
        rlwimi r31,r0,31,0,31
        rlwnm r3,r4,r5,6,7
        rlwnm. r3,r4,r5,6,7
        rlwnm r31,r0,r17,31,0
    }
#endif
    return 0;
}
